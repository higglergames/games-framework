#pragma once

#include "image.hpp"

// A Windows icon file (.ico), which holds one picture at the sizes Windows shows it at: in the taskbar, a window's title
// and Explorer, at each display scale.
class IconFile
{
public:
    // The sizes an icon is written at, in pixels on a side, from the largest.
    static constexpr std::array<int, 8> SIZES { 256, 64, 48, 40, 32, 24, 20, 16 };

    // Writes the picture, in sRGB with straight alpha, shrunk to each size. One that isn't square is centred, with
    // nothing beside it. Throws if its longer side is less than 256 pixels, as it would be blurred, or the file can't be
    // written.
    static void write(const Image& picture, const std::filesystem::path& path);

    // Only static functions: there is nothing to create.
    IconFile() = delete;

private:
    // The picture shrunk to size pixels on a side, 4 bytes a pixel, row by row from the top: blue, green, red and alpha,
    // as Windows keeps them.
    [[nodiscard]] static std::vector<std::uint8_t> shrunk(const Image& picture, int size);
};
