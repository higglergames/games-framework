#include "icon_file.hpp"

#include "platforms/file_replacer.hpp"

namespace
{
    constexpr int BYTES_PER_PIXEL = 4;

    // The file's header, and what it says of each picture.
    constexpr std::size_t HEADER_SIZE = 6;
    constexpr std::size_t ENTRY_SIZE  = 16;

    // Adds the number to the file, least significant byte first.
    template <std::integral Number>
    void append(std::string& file, const Number number)
    {
        const auto bytes = std::bit_cast<std::array<char, sizeof(Number)>>(number);

        file.append(bytes.data(), bytes.size());
    }

    // How many bytes a row of the mask has: a bit a pixel, in whole groups of 4 bytes.
    [[nodiscard]] constexpr int mask_row_size(const int size)
    {
        return (size + 31) / 32 * 4;
    }

    // sRGB from 0 to 255 to linear light, from 0 to 1, and back.
    [[nodiscard]] float to_linear(const std::uint8_t value)
    {
        const float srgb = static_cast<float>(value) / 255.0f;

        return srgb <= 0.04045f ? srgb / 12.92f : std::pow((srgb + 0.055f) / 1.055f, 2.4f);
    }

    [[nodiscard]] std::uint8_t to_srgb(const float linear)
    {
        const float srgb = linear <= 0.0031308f ? linear * 12.92f : 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f;

        return static_cast<std::uint8_t>(std::lround(std::clamp(srgb, 0.0f, 1.0f) * 255.0f));
    }

    // A size of the picture as the file holds it: a bitmap without its file header, from the bottom row up, then a mask.
    [[nodiscard]] std::string bitmap_of(const std::vector<std::uint8_t>& pixels, const int size)
    {
        std::string bitmap;

        // Its height counts the mask too.
        append<std::uint32_t>(bitmap, sizeof(BITMAPINFOHEADER));
        append<std::int32_t>(bitmap, size);
        append<std::int32_t>(bitmap, size * 2);
        append<std::uint16_t>(bitmap, 1);
        append<std::uint16_t>(bitmap, BYTES_PER_PIXEL * 8);
        append<std::uint32_t>(bitmap, BI_RGB);

        // The picture's bytes, the pixels per metre and the palette, which don't matter here.
        bitmap.append(5 * sizeof(std::uint32_t), '\0');

        const std::size_t row_size = static_cast<std::size_t>(size) * BYTES_PER_PIXEL;

        for (const auto row : pixels | std::views::chunk(row_size) | std::views::reverse)
        {
            bitmap.append_range(row | std::views::transform([](const std::uint8_t value) { return static_cast<char>(value); }));
        }

        // The mask is for screens without alpha. Windows leaves it out where the pixels have some.
        bitmap.append(static_cast<std::size_t>(mask_row_size(size)) * static_cast<std::size_t>(size), '\0');

        return bitmap;
    }
}

void IconFile::write(const Image& picture, const Image& small_picture, const std::filesystem::path& path)
{
    check_size(picture, SIZES.front());
    check_size(small_picture, LARGEST_SMALL_SIZE);

    std::string file;
    std::string bitmaps;

    // Always 0, 1 for an icon, and how many pictures it has.
    append<std::uint16_t>(file, 0);
    append<std::uint16_t>(file, 1);
    append<std::uint16_t>(file, static_cast<std::uint16_t>(SIZES.size()));

    for (const int size : SIZES)
    {
        const std::string bitmap = bitmap_of(shrunk(size > LARGEST_SMALL_SIZE ? picture : small_picture, size), size);

        // 256 doesn't fit in a byte, and is written as 0.
        append<std::uint8_t>(file, static_cast<std::uint8_t>(size % 256));
        append<std::uint8_t>(file, static_cast<std::uint8_t>(size % 256));

        // No palette, and a byte that is always 0.
        append<std::uint16_t>(file, 0);
        append<std::uint16_t>(file, 1);
        append<std::uint16_t>(file, BYTES_PER_PIXEL * 8);
        append<std::uint32_t>(file, static_cast<std::uint32_t>(bitmap.size()));
        append<std::uint32_t>(file, static_cast<std::uint32_t>(HEADER_SIZE + SIZES.size() * ENTRY_SIZE + bitmaps.size()));

        bitmaps += bitmap;
    }

    platform::FileReplacer { path }.replace(file + bitmaps);
}

void IconFile::check_size(const Image& picture, const int size)
{
    if (std::max(picture.width(), picture.height()) < size)
    {
        throw std::runtime_error(std::format("The icon's sizes up to {} pixels need a picture of at least {} x {} pixels, not {} x {}", size, size, size, picture.width(), picture.height()));
    }
}

std::vector<std::uint8_t> IconFile::shrunk(const Image& picture, const int size)
{
    // Looked up, as a picture has millions of values.
    std::array<float, 256> linear { };

    for (std::size_t value = 0; value < linear.size(); ++value)
    {
        linear[value] = to_linear(static_cast<std::uint8_t>(value));
    }

    // The square around the picture, whose corner is at minus the margins in it.
    const int   side        = std::max(picture.width(), picture.height());
    const float left_margin = static_cast<float>(side - picture.width()) / 2.0f;
    const float top_margin  = static_cast<float>(side - picture.height()) / 2.0f;
    const float step        = static_cast<float>(side) / static_cast<float>(size);

    // How much of the picture's pixel, from pixel to pixel + 1, is between start and end.
    const auto covered = [](const int pixel, const float start, const float end)
    {
        return std::max(0.0f, std::min(end, static_cast<float>(pixel + 1)) - std::max(start, static_cast<float>(pixel)));
    };

    std::vector<std::uint8_t> pixels;

    for (int row = 0; row < size; ++row)
    {
        const float top    = static_cast<float>(row) * step - top_margin;
        const float bottom = top + step;

        for (int column = 0; column < size; ++column)
        {
            const float left  = static_cast<float>(column) * step - left_margin;
            const float right = left + step;

            // The average of what it covers, in linear light, each pixel counting by how opaque it is.
            float red   = 0.0f;
            float green = 0.0f;
            float blue  = 0.0f;
            float alpha = 0.0f;

            for (int y = std::max(0, static_cast<int>(std::floor(top))); y < std::min(picture.height(), static_cast<int>(std::ceil(bottom))); ++y)
            {
                for (int x = std::max(0, static_cast<int>(std::floor(left))); x < std::min(picture.width(), static_cast<int>(std::ceil(right))); ++x)
                {
                    const std::size_t index  = static_cast<std::size_t>(y) * static_cast<std::size_t>(picture.width()) + static_cast<std::size_t>(x);
                    const rgba8&      pixel  = picture.pixels()[index];
                    const float       weight = covered(x, left, right) * covered(y, top, bottom) * static_cast<float>(pixel.a) / 255.0f;

                    red   += linear[pixel.r] * weight;
                    green += linear[pixel.g] * weight;
                    blue  += linear[pixel.b] * weight;
                    alpha += weight;
                }
            }

            const float share = alpha > 0.0f ? 1.0f / alpha : 0.0f;

            pixels.push_back(to_srgb(blue * share));
            pixels.push_back(to_srgb(green * share));
            pixels.push_back(to_srgb(red * share));
            pixels.push_back(static_cast<std::uint8_t>(std::lround(std::min(alpha / (step * step), 1.0f) * 255.0f)));
        }
    }

    return pixels;
}
