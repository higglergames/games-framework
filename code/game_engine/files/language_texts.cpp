#include "language_texts.hpp"
#include "line_parser.hpp"

#include "core/logger.hpp"
#include "core/utf8.hpp"

namespace
{
    constexpr std::string_view FILE_VERSION = "1";

    // What utf8 makes of bytes that aren't UTF-8.
    constexpr char32_t BROKEN_CHARACTER = 0xFFFD;

    // Those before it, such as a new line, aren't drawn.
    constexpr char32_t FIRST_DRAWN_CHARACTER = U' ';
}

// Reads a file into the texts, as LanguageTexts describes.
class LanguageTexts::Reader final : public LineParser
{
public:
    // The file's names must be among those in english, unless it is null.
    Reader(const TextFile& file, const texts* const english)
        : LineParser(file.path())
        , m_english(english)
    {
        parse(file.content());

        if (!m_has_version)
        {
            fail("The file is empty");
        }
    }

    [[nodiscard]] texts take_texts()
    {
        return std::move(m_read);
    }

private:
    void parse_line(std::string_view line) override
    {
        const std::string_view name = take_word(line);

        if (name.empty())
        {
            return;
        }

        if (!m_has_version)
        {
            if (name != "version" || trim(line) != FILE_VERSION)
            {
                fail(std::format("The first line isn't 'version {}'", FILE_VERSION));
            }

            m_has_version = true;
            return;
        }

        if (m_english != nullptr && !m_english->contains(name))
        {
            fail(std::format("There is no text named '{}' in English", name));
        }

        if (!m_read.try_emplace(std::string { name }, unescaped(trim(line))).second)
        {
            fail(std::format("There is already a text named '{}'", name));
        }
    }

    // The text with its \n, \# and \\ replaced.
    [[nodiscard]] std::string unescaped(const std::string_view written) const
    {
        if (written.empty())
        {
            fail("The text is missing");
        }

        if (core::utf8::decode(written).contains(BROKEN_CHARACTER))
        {
            fail("The text isn't UTF-8. Save the file in that encoding");
        }

        std::string text;

        for (std::size_t index = 0; index < written.size(); ++index)
        {
            if (written[index] != '\\')
            {
                text.push_back(written[index]);
                continue;
            }

            ++index;

            const char escaped = index < written.size() ? written[index] : '\0';

            switch (escaped)
            {
                case 'n':  text.push_back('\n');    break;
                case '#':
                case '\\': text.push_back(escaped); break;
                default:   fail("Only n, # and \\ go after a \\ in a text");
            }
        }

        return text;
    }

    const texts* m_english { };

    bool  m_has_version { };
    texts m_read;
};

LanguageTexts::LanguageTexts(const TextFile& english)
    : m_texts(Reader { english, nullptr }.take_texts())
{
}

LanguageTexts::LanguageTexts(const TextFile& english, const TextFile& translation)
    : LanguageTexts(english)
{
    const texts translated = Reader { translation, &m_texts }.take_texts();

    std::string missing;

    for (auto& [name, text] : m_texts)
    {
        if (const auto found = translated.find(name); found != translated.end())
        {
            text = found->second;
        }
        else
        {
            missing += std::format("{}{}", missing.empty() ? "" : ", ", name);
        }
    }

    if (!missing.empty())
    {
        core::Logger::info("{} doesn't have these texts, which show in English: {}", core::utf8::to_string(translation.path()), missing);
    }
}

const std::string& LanguageTexts::text(const std::string_view name) const
{
    const auto found = m_texts.find(name);

    if (found == m_texts.end())
    {
        throw std::runtime_error(std::format("There is no text named '{}'", name));
    }

    return found->second;
}

bool LanguageTexts::contains(const std::string_view name) const
{
    return m_texts.contains(name);
}

std::u32string LanguageTexts::characters() const
{
    std::set<char32_t> found;

    for (const std::string& text : m_texts | std::views::values)
    {
        found.insert_range(core::utf8::decode(text));
    }

    return found | std::views::filter([](const char32_t character) { return character >= FIRST_DRAWN_CHARACTER; }) | std::ranges::to<std::u32string>();
}
