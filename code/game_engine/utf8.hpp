#pragma once

// Turns UTF-8 text, the encoding the framework keeps its strings in, into characters and back.
class Utf8
{
public:
    // Only static functions: there is nothing to create.
    Utf8() = delete;

    // The characters of UTF-8 text. Broken byte sequences become U+FFFD, which fonts draw as the missing glyph,
    // one for each longest piece that could have started a character, as Unicode recommends. Sequences that are
    // well formed but longer than the character needs, or that hold a UTF-16 surrogate or a value past U+10FFFF,
    // are broken too, so encoding the characters again gives the same text.
    [[nodiscard]] static std::u32string decode(std::string_view text);

    // The characters as UTF-8 text. Values that aren't characters, such as UTF-16 surrogates, become U+FFFD.
    [[nodiscard]] static std::string encode(std::u32string_view characters);

    // The path as UTF-8 text, to show in messages and logs. Unlike path.string(), which goes through the ANSI
    // code page and throws for a character it has no byte for, such as 游 on a Western Windows, this never
    // throws: a UTF-16 surrogate without its pair, which Windows allows in names, becomes U+FFFD.
    [[nodiscard]] static std::string from_path(const std::filesystem::path& path);

    // The path that UTF-8 text names, such as a file name read from a file. Unlike std::filesystem::path made
    // from narrow text, which reads it in the ANSI code page, this reads it as UTF-8, and it never throws: broken
    // byte sequences become U+FFFD, as in decode.
    [[nodiscard]] static std::filesystem::path to_path(std::string_view text);

private:
    // What a lead byte says about the character it starts: its length in bytes, its highest bits, and the range
    // its second byte must be in. Unicode narrows that range after some lead bytes, which keeps out sequences
    // longer than they need to be, surrogates and values past U+10FFFF.
    struct sequence
    {
        std::size_t   length { };
        char32_t      character { };
        unsigned char second_lowest { };
        unsigned char second_highest { };
    };

    // Nothing for a byte that can't start a character.
    [[nodiscard]] static std::optional<sequence> sequence_from(unsigned char lead);
};
