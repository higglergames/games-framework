#pragma once

#include "interface_layout.hpp"
#include "files/language_texts.hpp"
#include "files/settings_file.hpp"

// The languages a game has, and its texts in the one the player chose: the one in the player's settings, or, before they
// choose, the one Windows is in, or English if the game doesn't have that. The texts are in a folder, a file for each
// language, such as ro.txt, as LanguageTexts describes.
class Languages
{
public:
    struct settings
    {
        // The folder with the texts.
        std::filesystem::path directory;

        // The languages, in the order the player goes through them, by Windows' codes for them, such as "ro", which are
        // also the names of their files. Each is there once, and "en" is one of them, as English has every text.
        std::vector<std::string> codes;

        // The names of the texts the game shows itself, besides those its interface file names.
        std::vector<std::string> needed_texts;
    };

    // The player's settings must outlive it. Throws if a file is missing or has a mistake, or a needed text is missing.
    Languages(settings settings, SettingsFile& player_settings);

    // The texts in the language now. They are replaced when it changes, so don't keep them.
    [[nodiscard]] const LanguageTexts& texts() const;

    // The code of the language now, such as "ro".
    [[nodiscard]] const std::string& code() const;

    // Changes the layout to the next language, going round from the last to the first, and keeps it in the player's
    // settings. Throws, changing nothing, if its file has a mistake.
    void next(InterfaceLayout& layout);

    // Reads the language's texts again, such as when a file was saved, and changes the layout to them. Throws, changing
    // nothing, if a file has a mistake or a needed text is missing.
    void reload(InterfaceLayout& layout);

    // The files of all the languages, for a FileWatcher each.
    [[nodiscard]] std::vector<std::filesystem::path> files() const;

private:
    [[nodiscard]] std::filesystem::path file_of(std::string_view code) const;

    // The language's texts, with every needed one there. Throws as the constructor does.
    [[nodiscard]] std::unique_ptr<LanguageTexts> read(std::string_view code) const;

    // The number of the one in the player's settings, or else Windows' one, or else English.
    [[nodiscard]] std::size_t first_language() const;

    // Shows the texts in the layout, and keeps them once it did.
    void show(std::unique_ptr<LanguageTexts> texts, InterfaceLayout& layout);

    settings      m_settings;
    SettingsFile& m_player_settings;

    // Its number among the game's languages.
    std::size_t m_language { };

    // The layout keeps a pointer to them, so new ones are made beside them.
    std::unique_ptr<LanguageTexts> m_texts;
};
