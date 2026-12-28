#pragma once

#include "line_parser.hpp"
#include "text_file.hpp"

// The game's texts in the player's language, by name, from a UTF-8 file for each language: a text a line, its name, then
// the text.
//
//     # Comments start with #, at the start of a line or after a space.
//     version 1
//     menu.easy   Easy
//     menu.quit   Quit the game
//     about       Made by us.\nThanks for playing!
//
// In a text, \n is a new line, \# a # and \\ a \.
//
// English has every text. One that another language doesn't have yet shows in English. FontAtlas draws a character at a
// time from left to right, so languages that join their letters or are written from the right, such as Arabic, don't
// show right.
class LanguageTexts
{
public:
    // The texts in English. Throws if the file has a mistake, saying on which line.
    explicit LanguageTexts(const TextFile& english);

    // The texts in another language. Those it doesn't have are logged. Throws if either file has a mistake, or the
    // translation has a name that English doesn't.
    LanguageTexts(const TextFile& english, const TextFile& translation);

    // The text with the name. Throws if there is none.
    [[nodiscard]] const std::string& text(std::string_view name) const;

    [[nodiscard]] bool contains(std::string_view name) const;

    // Every character in the texts, each once and in order, for FontAtlas::settings.
    [[nodiscard]] std::u32string characters() const;

private:
    using texts = std::map<std::string, std::string, std::less<>>;

    class Reader;

    texts m_texts;
};
