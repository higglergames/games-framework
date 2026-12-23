#include "interface_layout.hpp"

#include "fingerprint.hpp"
#include "utf8.hpp"
#include "controls/label.hpp"
#include "controls/picture.hpp"
#include "files/binary_file.hpp"

namespace
{
    using control_kind = InterfaceFile::control_kind;

    // The last of the characters every FontAtlas holds.
    constexpr char32_t LAST_USUAL_CHARACTER = 255;

    // The thing with the name. Throws, saying what it is, if there is none.
    template <typename Things>
    [[nodiscard]] auto& found(Things& things, const std::string_view what, const std::string_view name)
    {
        const auto thing = things.find(name);

        if (thing == things.end())
        {
            throw std::runtime_error(std::format("The interface has no {} named '{}'", what, name));
        }

        return thing->second;
    }

    [[nodiscard]] bool is_group(const control_kind kind)
    {
        return kind == control_kind::panel || kind == control_kind::row || kind == control_kind::column;
    }

    // Whether both are made as the same class: a panel, a row and a column are all layout groups.
    [[nodiscard]] bool same_class(const control_kind first, const control_kind second)
    {
        return first == second || (is_group(first) && is_group(second));
    }

    [[nodiscard]] bool same(const core::rgb& first, const core::rgb& second)
    {
        return first.r == second.r && first.g == second.g && first.b == second.b;
    }

    // The control with the name, in the list or in one of its groups, or nothing.
    [[nodiscard]] const InterfaceFile::control* described_as(const std::vector<InterfaceFile::control>& controls, const std::string_view name)
    {
        for (const InterfaceFile::control& control : controls)
        {
            if (control.name == name)
            {
                return &control;
            }

            if (const InterfaceFile::control* const inside = described_as(control.controls, name); inside != nullptr)
            {
                return inside;
            }
        }

        return nullptr;
    }

    // The characters of the texts the file itself has in the font, each once and in order, such as a language's name in
    // its own letters.
    [[nodiscard]] std::u32string characters_in(const InterfaceFile& file, const std::string_view font)
    {
        std::set<char32_t> found;

        const auto add = [&](const auto& self, const std::vector<InterfaceFile::control>& controls) -> void
        {
            for (const InterfaceFile::control& control : controls)
            {
                const std::string& used = control.kind == control_kind::button ? file.button_styles().at(control.style).font : control.font;

                if (used == font && control.text_name.empty())
                {
                    found.insert_range(Utf8::decode(control.text));
                }

                self(self, control.controls);
            }
        };

        for (const std::vector<InterfaceFile::control>& controls : file.screens() | std::views::values)
        {
            add(add, controls);
        }

        // Only those FontAtlas doesn't hold already, so a font isn't made again for a changed text in English.
        return found | std::views::filter([](const char32_t character) { return character > LAST_USUAL_CHARACTER; }) | std::ranges::to<std::u32string>();
    }
}

InterfaceLayout::InterfaceLayout(const OpenGLFunctions& opengl, const InterfaceFile& file, const SpriteAtlas& atlas, const settings& settings)
    : m_opengl(opengl)
    , m_atlas(atlas)
    , m_settings(settings)
    , m_file(file)
{
    m_file.set_texts(settings.texts);

    check_sprites(m_file);
    take_definitions(m_file, settings.texts);

    for (const auto& [name, described] : m_file.screens())
    {
        fill(m_screens.try_emplace(name, name).first->second, described, { });
    }
}

void InterfaceLayout::reload(const InterfaceFile& file)
{
    change_to(file, m_settings.texts);
}

void InterfaceLayout::set_texts(const LanguageTexts& texts)
{
    change_to(m_file, &texts);
}

void InterfaceLayout::change_to(InterfaceFile file, const LanguageTexts* const texts)
{
    // Everything that can be wrong first, so a mistake leaves the interface as it was.
    file.set_texts(texts);

    check_sprites(file);
    check_in_use(file);
    take_definitions(file, texts);

    for (const auto& [name, described] : file.screens())
    {
        const auto before = m_file.screens().find(name);

        fill(m_screens.try_emplace(name, name).first->second, described, before != m_file.screens().end() ? before->second : controls { });
    }

    m_file           = std::move(file);
    m_settings.texts = texts;
}

InterfaceScreen& InterfaceLayout::screen(const std::string_view name)
{
    return found(m_screens, "screen", name);
}

const FontAtlas& InterfaceLayout::font(const std::string_view name) const
{
    return *found(m_fonts, "font", name).atlas;
}

const core::rgb& InterfaceLayout::color(const std::string_view name) const
{
    return found(m_colors, "color", name);
}

void InterfaceLayout::set_interface_scale(const float interface_scale)
{
    if (interface_scale == m_settings.interface_scale)
    {
        return;
    }

    m_settings.interface_scale = interface_scale;

    for (font_in_use& font : m_fonts | std::views::values)
    {
        make_font(font);
    }
}

void InterfaceLayout::make_font(font_in_use& font) const
{
    // Made from the font's name as a path, not as text, so any character in it is kept.
    std::filesystem::path cache_name = font.path.stem();

    // Without the interface scale, which follows a small window's size: the atlas made for a new scale replaces the one
    // before, rather than leaving a file for every size the window has had.
    cache_name += std::format("_{}px", font.size);

    // A file for each set of characters, so switching between languages doesn't make the atlases again each time.
    if (!font.characters.empty())
    {
        Fingerprint fingerprint;

        fingerprint.add(std::as_bytes(std::span { font.characters }));
        cache_name += std::format("_{}", fingerprint.to_string());
    }

    cache_name += ".png";

    const FontAtlas::settings settings { .pixel_size = font.size, .interface_scale = m_settings.interface_scale, .characters = font.characters };

    font.atlas.emplace(m_opengl, BinaryFile { font.path }, settings, m_settings.cache_directory / cache_name);
}

void InterfaceLayout::check_sprites(const InterfaceFile& file) const
{
    const auto check = [&](const std::string_view name, const std::size_t line)
    {
        try
        {
            static_cast<void>(m_atlas.find(name));
        }
        catch (const std::runtime_error& error)
        {
            throw std::runtime_error(std::format("{} (line {}): {}", Utf8::from_path(file.path()), line, error.what()));
        }
    };

    for (const InterfaceFile::button_style& style : file.button_styles() | std::views::values)
    {
        check(style.normal, style.line);
        check(style.hovered, style.line);
        check(style.pressed, style.line);
    }

    const auto check_controls = [&](const auto& self, const controls& described) -> void
    {
        for (const InterfaceFile::control& control : described)
        {
            // Labels, buttons, rows and columns have none.
            if (!control.sprite.empty())
            {
                check(control.sprite, control.line);
            }

            self(self, control.controls);
        }
    };

    for (const controls& described : file.screens() | std::views::values)
    {
        check_controls(check_controls, described);
    }
}

void InterfaceLayout::check_in_use(const InterfaceFile& file) const
{
    const auto fail = [&](const std::string_view message)
    {
        throw std::runtime_error(std::format("{}: {}", Utf8::from_path(file.path()), message));
    };

    for (const auto& [name, screen] : m_screens)
    {
        const auto now = file.screens().find(name);

        if (now == file.screens().end())
        {
            fail(std::format("the screen '{}' is gone", name));
        }

        for (const std::string& control : screen.found_names())
        {
            const InterfaceFile::control* const before = described_as(m_file.screens().at(name), control);
            const InterfaceFile::control* const after  = described_as(now->second, control);

            if (after == nullptr)
            {
                fail(std::format("the control '{}' in the screen '{}' is gone, and the game uses it", control, name));
            }

            if (!same_class(before->kind, after->kind))
            {
                fail(std::format("the control '{}' in the screen '{}' is another kind (line {}), and the game uses it", control, name, after->line));
            }

            // The game may have written on it.
            if (after->kind == control_kind::image && !before->font.empty() && after->font.empty())
            {
                fail(std::format("the image '{}' in the screen '{}' has no font anymore (line {}), and the game uses it", control, name, after->line));
            }
        }
    }
}

void InterfaceLayout::take_definitions(const InterfaceFile& file, const LanguageTexts* const texts)
{
    // The game can show any of the texts in any font.
    const std::u32string text_characters = texts != nullptr ? texts->characters() : std::u32string { };

    // The new fonts, and the changed ones, made apart first: one that can't be read then changes nothing.
    fonts made;

    for (const auto& [name, font] : file.fonts())
    {
        const std::filesystem::path path = m_settings.fonts_directory / Utf8::to_path(font.file);

        const std::u32string characters = text_characters + characters_in(file, name);

        if (const auto before = m_fonts.find(name); before != m_fonts.end() && before->second.path == path && before->second.size == font.size && before->second.characters == characters)
        {
            continue;
        }

        font_in_use& added = made[name];

        added.path       = path;
        added.size       = font.size;
        added.characters = characters;

        make_font(added);
    }

    // A changed one is made again where it is, from the cache file just written, as the controls point to it.
    for (auto& [name, font] : made)
    {
        if (const auto before = m_fonts.find(name); before != m_fonts.end())
        {
            before->second.path       = font.path;
            before->second.size       = font.size;
            before->second.characters = font.characters;

            make_font(before->second);
        }
    }

    // Moves the new ones over without moving the fonts themselves.
    m_fonts.merge(made);

    for (const auto& [name, color] : file.colors())
    {
        m_colors.insert_or_assign(name, color);
    }

    m_button_styles.clear();

    for (const auto& [name, style] : file.button_styles())
    {
        m_button_styles.emplace(name, Button::style
        {
            .atlas       = &m_atlas,
            .normal      = &m_atlas.find(style.normal),
            .hovered     = &m_atlas.find(style.hovered),
            .pressed     = &m_atlas.find(style.pressed),
            .border      = style.border,
            .font        = font_or_none(style.font),
            .label_color = style.color,
            .padding     = style.padding
        });
    }
}

void InterfaceLayout::fill(InterfaceScreen& screen, const controls& described, const controls& described_before) const
{
    InterfaceScreen::released_controls released = screen.release();

    for (const InterfaceFile::control& control : described)
    {
        screen.add(build(screen, control, described_before, released), { .at = control.at, .pivot = control.pivot, .offset = control.offset });
    }

    // Those the game added go after the file's.
    for (InterfaceScreen::placed_control& placed : released.placed_by_game)
    {
        screen.add(std::move(placed.control), placed.place);
    }
}

std::unique_ptr<Control> InterfaceLayout::build(InterfaceScreen& screen, const InterfaceFile::control& described, const controls& described_before, InterfaceScreen::released_controls& released) const
{
    const InterfaceFile::control* const before = described_as(described_before, described.name);

    std::unique_ptr<Control> control;

    if (before != nullptr && same_class(before->kind, described.kind))
    {
        control = std::move(released.named.at(described.name));
        change(*control, *before, described);
    }
    else
    {
        control = make(described);
    }

    screen.set_name(described.name, *control);

    if (is_group(described.kind))
    {
        LayoutGroup& group = static_cast<LayoutGroup&>(*control);

        for (const InterfaceFile::control& inside : described.controls)
        {
            group.add(build(screen, inside, described_before, released));
        }

        // Those the game added go after the file's.
        for (std::unique_ptr<Control>& added : released.added_by_game[described.name])
        {
            group.add(std::move(added));
        }
    }

    return control;
}

std::unique_ptr<Control> InterfaceLayout::make(const InterfaceFile::control& described) const
{
    switch (described.kind)
    {
        case control_kind::image:
        {
            const Picture::settings settings { .sprite = described.sprite, .text = described.text, .text_centre = described.text_centre };
            const Picture::style    style    { .atlas = &m_atlas, .font = font_or_none(described.font), .text_color = described.color };

            return std::make_unique<Picture>(settings, style);
        }

        case control_kind::label:
        {
            const Label::settings settings { .text = described.text, .alignment = described.text_align, .minimum_size = described.size.value_or(Label::settings { }.minimum_size) };
            const Label::style    style    { .font = font_or_none(described.font), .color = described.color };

            return std::make_unique<Label>(settings, style);
        }

        case control_kind::button:
        {
            const Button::settings settings { .label = described.text, .minimum_size = described.size.value_or(Button::settings { }.minimum_size) };

            return std::make_unique<Button>(settings, m_button_styles.at(described.style));
        }

        case control_kind::panel:
        case control_kind::row:
        case control_kind::column:
            break;
    }

    return std::make_unique<LayoutGroup>(group_settings(described));
}

void InterfaceLayout::change(Control& control, const InterfaceFile::control& before, const InterfaceFile::control& now) const
{
    const bool new_text = before.text != now.text;

    switch (now.kind)
    {
        case control_kind::image:
        {
            Picture& picture = static_cast<Picture&>(control);

            // The text goes before its font, and comes after it.
            if (new_text && now.text.empty())
            {
                picture.set_text({ });
            }

            picture.set_font(font_or_none(now.font));
            picture.set_text_centre(now.text_centre);

            if (new_text)
            {
                picture.set_text(now.text);
            }

            // The game's own sprite and color stay until the file's change.
            if (before.sprite != now.sprite)
            {
                picture.set_sprite(now.sprite);
            }

            if (!same(before.color, now.color))
            {
                picture.set_text_color(now.color);
            }

            break;
        }

        case control_kind::label:
        {
            Label& label = static_cast<Label&>(control);

            label.set_style({ .font = font_or_none(now.font), .color = now.color });
            label.set_alignment(now.text_align);
            label.set_minimum_size(now.size.value_or(Label::settings { }.minimum_size));

            if (new_text)
            {
                label.set_text(now.text);
            }

            break;
        }

        case control_kind::button:
        {
            Button& button = static_cast<Button&>(control);

            button.set_style(m_button_styles.at(now.style));
            button.set_minimum_size(now.size.value_or(Button::settings { }.minimum_size));

            if (new_text)
            {
                button.set_label(now.text);
            }

            break;
        }

        case control_kind::panel:
        case control_kind::row:
        case control_kind::column:
            static_cast<LayoutGroup&>(control).set_settings(group_settings(now));
            break;
    }
}

LayoutGroup::settings InterfaceLayout::group_settings(const InterfaceFile::control& described) const
{
    const bool panel = described.kind == control_kind::panel;

    return
    {
        .direction      = described.direction,
        .alignment      = described.alignment,
        .spacing        = described.spacing,
        .padding        = described.padding,
        .atlas          = panel ? &m_atlas : nullptr,
        .background     = panel ? &m_atlas.find(described.sprite) : nullptr,
        .border         = described.border,
        .keyboard_focus = described.keyboard
    };
}

const FontAtlas* InterfaceLayout::font_or_none(const std::string_view name) const
{
    return name.empty() ? nullptr : &font(name);
}
