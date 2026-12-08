#include "utf8.hpp"

// Stands in for broken or impossible characters.
constexpr char32_t REPLACEMENT_CHARACTER = 0xFFFD;

// UTF-16 keeps these for its surrogate pairs, so they aren't characters.
constexpr char32_t FIRST_SURROGATE = 0xD800;
constexpr char32_t LAST_SURROGATE  = 0xDFFF;

constexpr char32_t LAST_CHARACTER = 0x10FFFF;

std::u32string Utf8::decode(const std::string_view text)
{
    std::u32string characters;

    for (std::size_t index = 0; index < text.size(); )
    {
        const auto lead = static_cast<unsigned char>(text[index]);

        // The lead byte says how many bytes the character has, and holds its highest bits.
        std::size_t length    { };
        char32_t    character { };

        if (lead < 0x80)
        {
            length    = 1;
            character = lead;
        }
        else if ((lead & 0xE0) == 0xC0)
        {
            length    = 2;
            character = lead & 0x1F;
        }
        else if ((lead & 0xF0) == 0xE0)
        {
            length    = 3;
            character = lead & 0x0F;
        }
        else if ((lead & 0xF8) == 0xF0)
        {
            length    = 4;
            character = lead & 0x07;
        }
        else
        {
            characters.push_back(REPLACEMENT_CHARACTER);
            index += 1;
            continue;
        }

        // Each following byte starts with the bits 10 and holds 6 more bits.
        bool valid = index + length <= text.size();

        for (std::size_t offset = 1; valid && offset < length; ++offset)
        {
            const auto next = static_cast<unsigned char>(text[index + offset]);

            valid     = (next & 0xC0) == 0x80;
            character = character << 6 | (next & 0x3F);
        }

        characters.push_back(valid ? character : REPLACEMENT_CHARACTER);
        index += valid ? length : 1;
    }

    return characters;
}

std::string Utf8::encode(const std::u32string_view characters)
{
    std::string text;

    for (char32_t character : characters)
    {
        if (character > LAST_CHARACTER || (character >= FIRST_SURROGATE && character <= LAST_SURROGATE))
        {
            character = REPLACEMENT_CHARACTER;
        }

        // The lead byte says how many bytes follow, and each following byte starts with the bits 10 and holds 6
        // more bits.
        if (character < 0x80)
        {
            text.push_back(static_cast<char>(character));
        }
        else if (character < 0x800)
        {
            text.push_back(static_cast<char>(0xC0 | character >> 6));
            text.push_back(static_cast<char>(0x80 | (character & 0x3F)));
        }
        else if (character < 0x10000)
        {
            text.push_back(static_cast<char>(0xE0 | character >> 12));
            text.push_back(static_cast<char>(0x80 | (character >> 6 & 0x3F)));
            text.push_back(static_cast<char>(0x80 | (character & 0x3F)));
        }
        else
        {
            text.push_back(static_cast<char>(0xF0 | character >> 18));
            text.push_back(static_cast<char>(0x80 | (character >> 12 & 0x3F)));
            text.push_back(static_cast<char>(0x80 | (character >> 6 & 0x3F)));
            text.push_back(static_cast<char>(0x80 | (character & 0x3F)));
        }
    }

    return text;
}
