#pragma once

namespace platform
{
    // The language the user's Windows is in, for the one a game starts in before the player chooses.
    class UserLanguage
    {
    public:
        // Only static functions: there is nothing to create.
        UserLanguage() = delete;

        // The ISO 639 code of the language Windows shows its menus in, such as "ro" or "en": two letters, or three for a
        // language without a shorter code. It doesn't say the country, so Portuguese is "pt" in Brazil too. A game that
        // doesn't have the language picks another one.
        [[nodiscard]] static std::string code();

        // The same for a language by its number in Windows, or an empty text for a number that isn't a language.
        [[nodiscard]] static std::string code_of(LANGID language);
    };
}
