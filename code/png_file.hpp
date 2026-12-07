#pragma once

#include "binary_file.hpp"
#include "image.hpp"

// A PNG image read from a file into 8-bit RGBA, and written from one. Reading throws with the file name if the
// file isn't a PNG it can read, and writing if the file can't be written.
//
// It reads every standard PNG: gray, gray with alpha, RGB, RGBA and palette images, with 1 to 16 bits per
// channel, interlaced or not, and transparency from a tRNS chunk. 16-bit channels are rounded to 8 bits. Color
// profiles, gamma and text (iCCP, gAMA, sRGB, tEXt and others) are skipped, so the pixels are taken as sRGB, as
// almost every PNG is.
class PngFile
{
public:
    explicit PngFile(const BinaryFile& file);

    [[nodiscard]] const Image& image() const;

    // Saves the image as an 8-bit RGBA PNG, choosing for each row the filter that should compress best.
    static void write(const Image& image, const std::filesystem::path& path);

private:
    [[nodiscard]] static Image read(const BinaryFile& file);

    Image m_image;
};
