#include "languages.hpp"

#include "platforms/user_language.hpp"

namespace
{
    // The language that has every text.
    constexpr std::string_view ENGLISH = "en";

    // The name of the chosen language in the player's settings.
    constexpr std::string_view LANGUAGE_SETTING = "language";
}

Languages::Languages(settings settings, SettingsFile& player_settings)
    : m_settings(std::move(settings))
    , m_player_settings(player_settings)
{
    assert(std::ranges::count(m_settings.codes, ENGLISH) == 1);
    assert((std::set<std::string> { m_settings.codes.begin(), m_settings.codes.end() }.size() == m_settings.codes.size()));

    m_language = first_language();
    m_texts    = read(code());
}

const LanguageTexts& Languages::texts() const
{
    return *m_texts;
}

const std::string& Languages::code() const
{
    return m_settings.codes.at(m_language);
}

void Languages::next(InterfaceLayout& layout)
{
    const std::size_t next = (m_language + 1) % m_settings.codes.size();

    show(read(m_settings.codes[next]), layout);

    m_language = next;

    m_player_settings.set_text(LANGUAGE_SETTING, code());
}

void Languages::reload(InterfaceLayout& layout)
{
    show(read(code()), layout);
}

std::vector<std::filesystem::path> Languages::files() const
{
    return m_settings.codes | std::views::transform([this](const std::string& code) { return file_of(code); }) | std::ranges::to<std::vector>();
}

std::filesystem::path Languages::file_of(const std::string_view code) const
{
    return m_settings.directory / std::format("{}.txt", code);
}

std::unique_ptr<LanguageTexts> Languages::read(const std::string_view code) const
{
    const TextFile english { file_of(ENGLISH) };

    auto texts = code == ENGLISH ? std::make_unique<LanguageTexts>(english) : std::make_unique<LanguageTexts>(english, TextFile { file_of(code) });

    // The game asks for these only when it shows them, so a missing one is found here instead.
    for (const std::string& name : m_settings.needed_texts)
    {
        static_cast<void>(texts->text(name));
    }

    return texts;
}

std::size_t Languages::first_language() const
{
    const auto& codes = m_settings.codes;

    // Windows' language when the player hasn't chosen one, or their settings name one the game doesn't have.
    for (const std::string& wanted : { m_player_settings.get_text(LANGUAGE_SETTING, ""), platform::UserLanguage::code() })
    {
        if (const auto found = std::ranges::find(codes, wanted); found != codes.end())
        {
            return static_cast<std::size_t>(found - codes.begin());
        }
    }

    return static_cast<std::size_t>(std::ranges::find(codes, ENGLISH) - codes.begin());
}

void Languages::show(std::unique_ptr<LanguageTexts> texts, InterfaceLayout& layout)
{
    // The old ones are still there until the layout has the new ones.
    layout.set_texts(*texts);

    m_texts = std::move(texts);
}
