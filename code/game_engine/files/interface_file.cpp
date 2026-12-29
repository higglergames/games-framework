#include "interface_file.hpp"
#include "line_parser.hpp"

#include "core/utf8.hpp"

namespace
{
    constexpr std::string_view FILE_VERSION = "1";

    // How much further in each level is.
    constexpr std::size_t INDENTATION = 4;

    using control      = InterfaceFile::control;
    using control_kind = InterfaceFile::control_kind;

    [[nodiscard]] bool holds_controls(const control_kind kind)
    {
        return kind == control_kind::panel || kind == control_kind::row || kind == control_kind::column;
    }

    // Reads the file, as InterfaceFile describes.
    class InterfaceReader final : public LineParser
    {
    public:
        explicit InterfaceReader(const TextFile& file)
            : LineParser(file.path())
        {
            parse(file.content());

            if (!m_has_version)
            {
                fail("The file is empty");
            }
        }

        std::map<std::string, InterfaceFile::font, std::less<>>         fonts;
        std::map<std::string, core::rgb, std::less<>>                   colors;
        std::map<std::string, InterfaceFile::button_style, std::less<>> button_styles;
        std::map<std::string, std::vector<control>, std::less<>>        screens;

    private:
        void parse_line(std::string_view line) override
        {
            if (trim(line).empty())
            {
                return;
            }

            const std::size_t level   = level_of(line);
            const auto        keyword = take_word(line);

            if (!m_has_version)
            {
                read_version(keyword, line, level);
            }
            else if (level > 0)
            {
                read_control(keyword, line, level);
            }
            else
            {
                read_definition(keyword, line);
            }

            if (!trim(line).empty())
            {
                fail(std::format("'{}' is left over", trim(line)));
            }
        }

        // How many levels in the line starts.
        [[nodiscard]] std::size_t level_of(const std::string_view line) const
        {
            const std::size_t spaces = line.find_first_not_of(' ');

            if (line[spaces] == '\t')
            {
                fail("Lines are indented with spaces, not tabs");
            }

            if (spaces % INDENTATION != 0)
            {
                fail(std::format("It starts {} spaces in, not a multiple of {}", spaces, INDENTATION));
            }

            return spaces / INDENTATION;
        }

        void read_version(const std::string_view keyword, std::string_view& line, const std::size_t level)
        {
            if (keyword != "version" || level > 0)
            {
                fail("The first line isn't the version");
            }

            if (const std::string_view version = take_word(line); version != FILE_VERSION)
            {
                fail(std::format("Version {} can't be read, only {}", version, FILE_VERSION));
            }

            m_has_version = true;
        }

        // A line that isn't indented: a font, a color, a button style or a screen.
        void read_definition(const std::string_view keyword, std::string_view& line)
        {
            // What follows isn't in the screen before it.
            m_open.clear();

            if (keyword == "font")
            {
                InterfaceFile::font& font = define(fonts, "font", line);

                font.file = take(line, "font file");
                font.size = parse_float(take_word(line));

                if (font.size <= 0.0f)
                {
                    fail("A font's size has to be more than 0");
                }
            }
            else if (keyword == "color")
            {
                auto& color  = define(colors, "color", line);
                const auto values = take_vec3(line);

                if (std::min({ values.x, values.y, values.z }) < 0.0f || std::max({ values.x, values.y, values.z }) > 1.0f)
                {
                    fail("A color's red, green and blue go from 0 to 1");
                }

                color = { values.x, values.y, values.z };
            }
            else if (keyword == "button_style")
            {
                read_button_style(define(button_styles, "button style", line), line);
            }
            else if (keyword == "screen")
            {
                m_open.push_back(&define(screens, "screen", line));
                m_names.clear();
            }
            else
            {
                fail(std::format("Unknown keyword '{}', which isn't a font, color, button_style or screen. A control is indented in its screen", keyword));
            }
        }

        void read_button_style(InterfaceFile::button_style& style, std::string_view& line)
        {
            style.normal  = take(line, "normal sprite");
            style.hovered = take(line, "hovered sprite");
            style.pressed = take(line, "pressed sprite");
            style.line    = line_number();

            read_properties(line, [&](const std::string_view property)
            {
                if      (property == "border")  style.border  = take_size(line);
                else if (property == "padding") style.padding = take_padding(line);
                else if (property == "font")    style.font    = take_known(fonts, "font", line);
                else if (property == "color")   style.color   = take_color(line);
                else return false;

                return true;
            });
        }

        void read_control(const std::string_view keyword, std::string_view& line, const std::size_t level)
        {
            if (m_open.empty())
            {
                fail("Only what is in a screen is indented");
            }

            if (level > m_open.size())
            {
                fail("It is further in than what it could be in: a screen, panel, row or column");
            }

            // Back out of the panels it isn't in.
            m_open.resize(level);

            control read;

            read.kind = kind_of(keyword);
            read.name = take(line, "name");
            read.line = line_number();

            if (!m_names.insert_or_assign(read.name, true).second)
            {
                fail(std::format("There is already a control named '{}' in this screen", read.name));
            }

            switch (read.kind)
            {
                case control_kind::image:  read.sprite    = take(line, "sprite");                            break;
                case control_kind::label:  read.font      = take_known(fonts, "font", line);                 break;
                case control_kind::button: read.style     = take_known(button_styles, "button style", line); break;
                case control_kind::panel:  read.sprite    = take(line, "background sprite");                 break;
                case control_kind::row:    read.direction = layout_direction::horizontal;                    break;
                case control_kind::column: read.direction = layout_direction::vertical;                      break;
            }

            const bool in_screen = level == 1;

            read_properties(line, [&](const std::string_view property)
            {
                return read_place(read, property, line, in_screen) || read_group_property(read, property, line, in_screen) || read_content(read, property, line);
            });

            const bool has_text = !read.text.empty() || !read.text_name.empty();

            if (has_text && read.kind == control_kind::image && read.font.empty())
            {
                fail("An image with a text needs a font");
            }

            if (has_text && read.kind == control_kind::button && button_styles.at(read.style).font.empty())
            {
                fail(std::format("The button has a text, but its style '{}' has no font", read.style));
            }

            // The one it is in holds still while its controls are read: the next control beside it closes it first.
            control& added = m_open.back()->emplace_back(std::move(read));

            if (holds_controls(added.kind))
            {
                m_open.push_back(&added.controls);
            }
        }

        [[nodiscard]] control_kind kind_of(const std::string_view keyword) const
        {
            if (keyword == "image")  return control_kind::image;
            if (keyword == "label")  return control_kind::label;
            if (keyword == "button") return control_kind::button;
            if (keyword == "panel")  return control_kind::panel;
            if (keyword == "row")    return control_kind::row;
            if (keyword == "column") return control_kind::column;

            fail(std::format("Unknown control '{}', which isn't an image, label, button, panel, row or column", keyword));
        }

        // Each of these reads the property if it is one of its own that the control has, and returns whether it was.
        [[nodiscard]] bool read_place(control& read, const std::string_view property, std::string_view& line, const bool in_screen)
        {
            if (property != "at" && property != "pivot" && property != "offset")
            {
                return false;
            }

            if (!in_screen)
            {
                fail(std::format("'{}' is only for a control directly in a screen: what it is in places this one", property));
            }

            if      (property == "at")    read.at     = take_pair(line);
            else if (property == "pivot") read.pivot  = take_pair(line);
            else                          read.offset = take_pair(line);

            return true;
        }

        [[nodiscard]] bool read_group_property(control& read, const std::string_view property, std::string_view& line, const bool in_screen)
        {
            if (!holds_controls(read.kind))
            {
                return false;
            }

            const bool panel = read.kind == control_kind::panel;

            if      (property == "spacing")         read.spacing   = take_size(line);
            else if (property == "padding")         read.padding   = take_padding(line);
            else if (property == "align")           read.alignment = take_layout_alignment(line);
            else if (property == "border" && panel) read.border    = take_size(line);
            else if (property == "row" && panel)    read.direction = layout_direction::horizontal;
            else if (property == "column" && panel) read.direction = layout_direction::vertical;
            else if (property == "keyboard")
            {
                if (!in_screen)
                {
                    fail("'keyboard' is only for a control directly in a screen: it covers everything in it");
                }

                read.keyboard = true;
            }
            else return false;

            return true;
        }

        [[nodiscard]] bool read_content(control& read, const std::string_view property, std::string_view& line)
        {
            if (holds_controls(read.kind))
            {
                return false;
            }

            const bool image  = read.kind == control_kind::image;
            const bool label  = read.kind == control_kind::label;
            const bool button = read.kind == control_kind::button;

            if      (property == "text")                       read_text(read, line);
            else if (property == "color" && !button)           read.color       = take_color(line);
            else if (property == "font" && image)              read.font        = take_known(fonts, "font", line);
            else if (property == "text_at" && image)           read.text_centre = take_pair(line);
            else if (property == "size" && (label || button))  read.size        = take_minimum_size(line);
            else if (property == "align" && label)             read.text_align  = take_text_alignment(line);
            else return false;

            return true;
        }

        // Reads the rest of the line, property by property: read reads one's values and returns whether there is such a
        // property.
        void read_properties(std::string_view& line, const std::function<bool(std::string_view)>& read) const
        {
            std::vector<std::string_view> given;

            while (!trim(line).empty())
            {
                const std::string_view property = take_word(line);

                if (std::ranges::contains(given, property))
                {
                    fail(std::format("'{}' is given twice", property));
                }

                given.push_back(property);

                if (!read(property))
                {
                    fail(std::format("'{}' isn't one of its properties", property));
                }
            }
        }

        // The next word, which must be there. what is what it is, for the message.
        [[nodiscard]] std::string take(std::string_view& line, const std::string_view what) const
        {
            const std::string_view word = take_word(line);

            if (word.empty())
            {
                fail(std::format("The {} is missing", what));
            }

            return std::string { word };
        }

        // Adds the thing named by the next word, which must be a new name.
        template <typename T>
        [[nodiscard]] T& define(std::map<std::string, T, std::less<>>& things, const std::string_view what, std::string_view& line) const
        {
            const std::string name = take(line, "name");

            const auto [added, is_new] = things.try_emplace(name);

            if (!is_new)
            {
                fail(std::format("There is already a {} named '{}'", what, name));
            }

            return added->second;
        }

        // The next word, which must be the name of one of the things.
        template <typename T>
        [[nodiscard]] std::string take_known(const std::map<std::string, T, std::less<>>& things, const std::string_view what, std::string_view& line) const
        {
            const std::string name = take(line, what);

            if (!things.contains(name))
            {
                fail(std::format("There is no {} named '{}' above", what, name));
            }

            return name;
        }

        [[nodiscard]] core::rgb take_color(std::string_view& line) const
        {
            return colors.at(take_known(colors, "color", line));
        }

        [[nodiscard]] core::vec2 take_pair(std::string_view& line) const
        {
            const float x = parse_float(take_word(line));
            const float y = parse_float(take_word(line));

            return { x, y };
        }

        // A number of pixels, which can't be below 0.
        [[nodiscard]] float take_size(std::string_view& line) const
        {
            const float size = parse_float(take_word(line));

            if (size < 0.0f)
            {
                fail(std::format("{} can't be below 0", size));
            }

            return size;
        }

        [[nodiscard]] core::vec2 take_minimum_size(std::string_view& line) const
        {
            const float width  = take_size(line);
            const float height = take_size(line);

            return { width, height };
        }

        // One number for both ways, or one for each.
        [[nodiscard]] core::vec2 take_padding(std::string_view& line) const
        {
            const float across = take_size(line);

            // No property starts like a number.
            const std::string_view rest = trim(line);

            const bool another = !rest.empty() && std::string_view { "0123456789.-" }.contains(rest.front());

            return { across, another ? take_size(line) : across };
        }

        [[nodiscard]] text_alignment take_text_alignment(std::string_view& line) const
        {
            const std::string_view word = take_word(line);

            if (word == "left")   return text_alignment::left;
            if (word == "centre") return text_alignment::centre;
            if (word == "right")  return text_alignment::right;

            fail(std::format("A label is aligned left, centre or right, not '{}'", word));
        }

        [[nodiscard]] layout_alignment take_layout_alignment(std::string_view& line) const
        {
            const std::string_view word = take_word(line);

            if (word == "start")   return layout_alignment::start;
            if (word == "centre")  return layout_alignment::centre;
            if (word == "end")     return layout_alignment::end;
            if (word == "stretch") return layout_alignment::stretch;

            fail(std::format("Its controls are aligned start, centre, end or stretch, not '{}'", word));
        }

        // The text in double quotes, or the name of one.
        void read_text(control& read, std::string_view& line) const
        {
            if (trim(line).starts_with('"'))
            {
                read.text = take_text(line);
            }
            else
            {
                read.text_name = take(line, "text");
            }
        }

        // The text in double quotes, which must be there.
        [[nodiscard]] std::string take_text(std::string_view& line) const
        {
            line = trim(line);

            std::string text;

            for (std::size_t index = 1; index < line.size(); ++index)
            {
                if (line[index] == '"')
                {
                    line.remove_prefix(index + 1);

                    if (!line.empty() && trim(line.substr(0, 1)).size() == 1)
                    {
                        fail("There is no space after a text");
                    }

                    return text;
                }

                if (line[index] != '\\')
                {
                    text.push_back(line[index]);
                    continue;
                }

                ++index;

                const char escaped = index < line.size() ? line[index] : '\0';

                switch (escaped)
                {
                    case 'n':  text.push_back('\n');    break;
                    case '"':
                    case '#':
                    case '\\': text.push_back(escaped); break;
                    default:   fail("Only n, \", # and \\ go after a \\ in a text");
                }
            }

            fail("The text has no closing quote. A # after a space starts a comment: write \\# in a text");
        }

        bool m_has_version { };

        // Where the controls go at each level: the screen's, then those of the panels, rows and columns open in it.
        std::vector<std::vector<control>*> m_open;

        // The names of the screen's controls so far.
        std::map<std::string, bool, std::less<>> m_names;
    };
}

InterfaceFile::InterfaceFile(const TextFile& file)
    : m_path(file.path())
{
    InterfaceReader reader { file };

    m_fonts         = std::move(reader.fonts);
    m_colors        = std::move(reader.colors);
    m_button_styles = std::move(reader.button_styles);
    m_screens       = std::move(reader.screens);
}

const std::filesystem::path& InterfaceFile::path() const
{
    return m_path;
}

void InterfaceFile::set_texts(const LanguageTexts* const texts)
{
    for (std::vector<control>& controls : m_screens | std::views::values)
    {
        set_texts(texts, controls);
    }
}

void InterfaceFile::set_texts(const LanguageTexts* const texts, std::vector<control>& controls) const
{
    for (auto& control : controls)
    {
        if (!control.text_name.empty())
        {
            if (texts == nullptr || !texts->contains(control.text_name))
            {
                throw std::runtime_error(std::format("{} (line {}): There is no text named '{}'. A text itself goes in double quotes", core::utf8::to_string(m_path), control.line, control.text_name));
            }

            control.text = texts->text(control.text_name);
        }

        set_texts(texts, control.controls);
    }
}

const std::map<std::string, InterfaceFile::font, std::less<>>& InterfaceFile::fonts() const
{
    return m_fonts;
}

const std::map<std::string, core::rgb, std::less<>>& InterfaceFile::colors() const
{
    return m_colors;
}

const std::map<std::string, InterfaceFile::button_style, std::less<>>& InterfaceFile::button_styles() const
{
    return m_button_styles;
}

const std::map<std::string, std::vector<InterfaceFile::control>, std::less<>>& InterfaceFile::screens() const
{
    return m_screens;
}
