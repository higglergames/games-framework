#pragma once

#include "image.hpp"

// A Windows icon file (.ico), which holds a picture at the sizes Windows shows it at: in the taskbar, a window's title
// and Explorer, at each display scale.
class IconFile
{
public:
    // The sizes an icon is written at, in pixels on a side, from the largest.
    static constexpr std::array<int, 8> SIZES { 256, 64, 48, 40, 32, 24, 20, 16 };

    // The largest size made from the picture for the small sizes, where details blur.
    static constexpr int LARGEST_SMALL_SIZE = 32;

    // Writes the pictures, in sRGB with straight alpha, shrunk to each size: small_picture up to LARGEST_SMALL_SIZE and
    // picture above it. They can be the same. One that isn't square is centred, with nothing beside it. Throws if the
    // longer side of picture is less than 256 pixels, or that of small_picture less than LARGEST_SMALL_SIZE, as they would
    // be blurred, or the file can't be written.
    static void write(const Image& picture, const Image& small_picture, const std::filesystem::path& path);

    // Only static functions: there is nothing to create.
    IconFile() = delete;

private:
    // Throws if the picture's longer side is less than size, the largest it is shrunk to.
    static void check_size(const Image& picture, int size);

    // The picture shrunk to size pixels on a side, 4 bytes a pixel, row by row from the top: blue, green, red and alpha,
    // as Windows keeps them.
    [[nodiscard]] static std::vector<std::uint8_t> shrunk(const Image& picture, int size);
};
