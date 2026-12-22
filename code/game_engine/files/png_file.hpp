#pragma once

#include "binary_file.hpp"
#include "image.hpp"

// A PNG image read from a file into 8-bit RGBA, and written from one. Reading throws with the file name if the
// file isn't a PNG it can read, and writing if the file can't be written.
//
// It reads every standard PNG: gray, gray with alpha, RGB, RGBA and palette images, with 1 to 16 bits per
// channel, interlaced or not, and transparency from a tRNS chunk. 16-bit channels are rounded to 8 bits. Color
// profiles and gamma (iCCP, gAMA, sRGB and others) are skipped, so the pixels are taken as sRGB, as almost every
// PNG is. A damaged chunk that isn't needed to show the image is left out, which includes tRNS: the image then loads
// without its transparency.
//
// It also reads and writes text: pieces of Latin-1 text, each under a keyword, that image viewers ignore. They
// let a file carry data about its image, such as where each glyph is in a font atlas.
class PngFile
{
public:
    // One piece of text, as a tEXt or zTXt chunk stores it.
    struct text
    {
        // 1 to 79 printable Latin-1 characters, without spaces at either end, such as "Description".
        std::string keyword;

        // Any Latin-1 characters except the null character, with lines ending in a line feed.
        std::string content;
    };

    explicit PngFile(const BinaryFile& file);

    [[nodiscard]] const Image& image() const;

    // Every piece of text, in the order the file has them. Damaged ones are left out, and compressed ones past
    // 16 MiB in all.
    [[nodiscard]] std::span<const text> texts() const;

    // The content of the first piece of text with the keyword, if there is one.
    [[nodiscard]] std::optional<std::string_view> find_text(std::string_view keyword) const;

    // Saves the image as an 8-bit RGBA PNG, choosing for each row the filter that should compress best, with the
    // texts compressed (as zTXt chunks) before the pixels. The file is replaced in one step, through a file beside
    // it, so it is never left half written. Throws if a keyword or content isn't valid, or the file can't be
    // written.
    static void write(const Image& image, const std::filesystem::path& path, std::span<const text> texts);

private:
    // What a file holds.
    struct contents
    {
        Image             image;
        std::vector<text> texts;
    };

    explicit PngFile(contents contents);

    [[nodiscard]] static contents read(const BinaryFile& file);

    Image             m_image;
    std::vector<text> m_texts;
};
