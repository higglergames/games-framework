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
        const std::optional<sequence> start = sequence_from(static_cast<unsigned char>(text[index]));

        // A byte that can't start a character.
        if (!start)
        {
            characters.push_back(REPLACEMENT_CHARACTER);
            index += 1;
            continue;
        }

        // Each following byte holds 6 more bits. Each is from 80 to BF, except the second, whose range is
        // narrower after some lead bytes.
        char32_t    character = start->character;
        std::size_t offset    = 1;

        for (; offset < start->length && index + offset < text.size(); ++offset)
        {
            const auto next = static_cast<unsigned char>(text[index + offset]);

            const unsigned char lowest  = offset == 1 ? start->second_lowest  : 0x80;
            const unsigned char highest = offset == 1 ? start->second_highest : 0xBF;

            if (next < lowest || next > highest)
            {
                break;
            }

            character = character << 6 | (next & 0x3F);
        }

        // A broken sequence, cut short by a byte that can't follow or by the end of the text, becomes one
        // replacement for the bytes it has so far, and the next character starts at the byte that broke it.
        characters.push_back(offset == start->length ? character : REPLACEMENT_CHARACTER);
        index += offset;
    }

    return characters;
}

std::optional<Utf8::sequence> Utf8::sequence_from(const unsigned char lead)
{
    // The lead byte says how many bytes the character has, and holds its highest bits. C0 and C1 could only start
    // a character that fits in one byte, and F5 to FF one above U+10FFFF.
    if (lead < 0x80)
    {
        return sequence { .length = 1, .character = lead, .second_lowest = 0x80, .second_highest = 0xBF };
    }

    if (lead < 0xC2)
    {
        return std::nullopt;
    }

    if (lead < 0xE0)
    {
        return sequence { .length = 2, .character = lead & 0x1Fu, .second_lowest = 0x80, .second_highest = 0xBF };
    }

    if (lead < 0xF0)
    {
        // After E0, below A0 would fit in two bytes. After ED, above 9F would be a surrogate.
        const unsigned char second_lowest  = lead == 0xE0 ? 0xA0 : 0x80;
        const unsigned char second_highest = lead == 0xED ? 0x9F : 0xBF;

        return sequence { .length = 3, .character = lead & 0x0Fu, .second_lowest = second_lowest, .second_highest = second_highest };
    }

    if (lead < 0xF5)
    {
        // After F0, below 90 would fit in three bytes. After F4, above 8F would be past U+10FFFF.
        const unsigned char second_lowest  = lead == 0xF0 ? 0x90 : 0x80;
        const unsigned char second_highest = lead == 0xF4 ? 0x8F : 0xBF;

        return sequence { .length = 4, .character = lead & 0x07u, .second_lowest = second_lowest, .second_highest = second_highest };
    }

    return std::nullopt;
}

std::string Utf8::from_path(const std::filesystem::path& path)
{
    const std::filesystem::path::string_type& units = path.native();

    // Windows keeps paths in UTF-16, which is turned into characters here, pairs of surrogates into one.
    std::u32string characters;

    characters.reserve(units.size());

    for (std::size_t index = 0; index < units.size(); ++index)
    {
        const auto unit = static_cast<char32_t>(units[index]);

        constexpr char32_t FIRST_LOW_SURROGATE = 0xDC00;

        const bool high = unit >= FIRST_SURROGATE && unit < FIRST_LOW_SURROGATE;

        if (high && index + 1 < units.size())
        {
            if (const auto next = static_cast<char32_t>(units[index + 1]); next >= FIRST_LOW_SURROGATE && next <= LAST_SURROGATE)
            {
                characters.push_back(0x10000 + ((unit - FIRST_SURROGATE) << 10) + (next - FIRST_LOW_SURROGATE));
                ++index;
                continue;
            }
        }

        // A surrogate left on its own becomes U+FFFD in encode.
        characters.push_back(unit);
    }

    return encode(characters);
}

std::filesystem::path Utf8::to_path(const std::string_view text)
{
    // Windows keeps paths in UTF-16: characters past U+FFFF take a pair of surrogates.
    std::filesystem::path::string_type units;

    units.reserve(text.size());

    for (const char32_t character : decode(text))
    {
        if (character < 0x10000)
        {
            units.push_back(static_cast<wchar_t>(character));
        }
        else
        {
            const char32_t above = character - 0x10000;

            units.push_back(static_cast<wchar_t>(FIRST_SURROGATE + (above >> 10)));
            units.push_back(static_cast<wchar_t>(0xDC00 + (above & 0x3FF)));
        }
    }

    return std::filesystem::path { std::move(units) };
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
