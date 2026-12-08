#pragma once

// Turns UTF-8 text, the encoding the framework keeps its strings in, into characters and back.
class Utf8
{
public:
    // Only static functions: there is nothing to create.
    Utf8() = delete;

    // The characters of UTF-8 text. Broken byte sequences become U+FFFD, which fonts draw as the missing glyph.
    [[nodiscard]] static std::u32string decode(std::string_view text);

    // The characters as UTF-8 text. Values that aren't characters, such as UTF-16 surrogates, become U+FFFD.
    [[nodiscard]] static std::string encode(std::u32string_view characters);
};
