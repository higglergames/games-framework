#pragma once

// An image in memory, with 8-bit red, green, blue and alpha for each pixel, row by row from the top.
class Image
{
public:
    static constexpr std::size_t BYTES_PER_PIXEL = 4;

    // pixels holds width x height pixels of BYTES_PER_PIXEL bytes. Throws if it holds a different number, or
    // if the image has no pixels.
    Image(int width, int height, std::vector<std::byte> pixels);

    [[nodiscard]] int                        width() const;
    [[nodiscard]] int                        height() const;
    [[nodiscard]] std::span<const std::byte> pixels() const;

    // The same image upside down. Texture takes rows from the bottom up, so an image goes in flipped.
    [[nodiscard]] Image flipped_vertically() const;

private:
    int                    m_width  { };
    int                    m_height { };
    std::vector<std::byte> m_pixels;
};
