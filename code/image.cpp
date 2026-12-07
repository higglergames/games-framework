#include "image.hpp"

Image::Image(const int width, const int height, std::vector<std::byte> pixels)
    : m_width(width)
    , m_height(height)
    , m_pixels(std::move(pixels))
{
    if (width <= 0 || height <= 0)
    {
        throw std::runtime_error(std::format("An image can't be {} x {}", width, height));
    }

    const std::size_t expected = static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * BYTES_PER_PIXEL;

    if (m_pixels.size() != expected)
    {
        throw std::runtime_error(std::format("A {} x {} image needs {} bytes of pixels, not {}", width, height, expected, m_pixels.size()));
    }
}

int Image::width() const
{
    return m_width;
}

int Image::height() const
{
    return m_height;
}

std::span<const std::byte> Image::pixels() const
{
    return m_pixels;
}

Image Image::flipped_vertically() const
{
    const std::size_t row_bytes = static_cast<std::size_t>(m_width) * BYTES_PER_PIXEL;

    std::vector<std::byte> flipped;
    flipped.reserve(m_pixels.size());

    for (std::size_t row = static_cast<std::size_t>(m_height); row-- > 0; )
    {
        const auto start = m_pixels.begin() + static_cast<std::ptrdiff_t>(row * row_bytes);

        flipped.insert(flipped.end(), start, start + static_cast<std::ptrdiff_t>(row_bytes));
    }

    return { m_width, m_height, std::move(flipped) };
}
