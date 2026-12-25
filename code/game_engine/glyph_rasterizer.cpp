#include "glyph_rasterizer.hpp"

#include "fingerprint.hpp"

#include "math/functions.hpp"

// A curve whose control point pulls it less than this far (squared, in pixels) from a straight line is drawn
// as one.
constexpr float STRAIGHT_ENOUGH = 0.333f;

// More is smoother but slower. 3 keeps every line within about a tenth of a pixel of the curve.
constexpr float CURVE_TOLERANCE = 3.0f;

void GlyphRasterizer::add_settings(Fingerprint& fingerprint)
{
    fingerprint.add(STRAIGHT_ENOUGH);
    fingerprint.add(CURVE_TOLERANCE);
}

GlyphRasterizer::GlyphRasterizer(const int width, const int height)
    : m_width(width)
    , m_height(height)
    , m_differences(pixel_count(width, height) + 1)
{
}

std::size_t GlyphRasterizer::pixel_count(const int width, const int height)
{
    if (width <= 0 || height <= 0)
    {
        throw std::runtime_error(std::format("A glyph image can't be {} x {}", width, height));
    }

    return static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
}

void GlyphRasterizer::add_line(const core::vec2& from, const core::vec2& to)
{
    const core::vec2 start = inside(from);
    const core::vec2 end   = inside(to);

    // A level line covers no height, so it adds no area.
    if (std::abs(start.y - end.y) <= std::numeric_limits<float>::epsilon())
    {
        return;
    }

    // Lines are walked from top to bottom. Going down adds area and going up takes it away, so the edges of a
    // closed outline cancel out everywhere except inside it.
    const bool       downwards = start.y < end.y;
    const float      sign      = downwards ? 1.0f : -1.0f;
    const core::vec2 top       = downwards ? start : end;
    const core::vec2 bottom    = downwards ? end : start;

    const float x_per_y = (bottom.x - top.x) / (bottom.y - top.y);

    // Both ends are inside the image, so the whole line is. Adding up x row by row can still drift a little past
    // them, to column -1 for a line ending at x = 0, so x is kept within them too.
    const float right_most = static_cast<float>(m_width - 1);

    float x = top.x;

    const int first_row = static_cast<int>(top.y);
    const int end_row   = std::min(m_height, static_cast<int>(std::ceil(bottom.y)));

    for (int row = first_row; row < end_row; ++row)
    {
        // The part of the line within this row.
        const float height = std::min(static_cast<float>(row + 1), bottom.y) - std::max(static_cast<float>(row), top.y);
        const float next_x = std::clamp(x + x_per_y * height, 0.0f, right_most);
        const float area   = height * sign;

        const float left  = std::min(x, next_x);
        const float right = std::max(x, next_x);

        const float left_floor   = std::floor(left);
        const float right_ceil   = std::ceil(right);
        const int   left_column  = static_cast<int>(left_floor);
        const int   right_column = static_cast<int>(right_ceil);

        float* const differences = m_differences.data() + static_cast<std::ptrdiff_t>(row) * m_width;

        if (right_column <= left_column + 1)
        {
            // Within one pixel: the part left of the line's middle goes to this pixel, the rest to the next.
            const float middle = 0.5f * (x + next_x) - left_floor;

            differences[left_column]     += area * (1.0f - middle);
            differences[left_column + 1] += area * middle;
        }
        else
        {
            // Across several pixels: the area grows by the same step in each whole pixel it crosses, with a
            // triangle at each end.
            const float step           = 1.0f / (right - left);
            const float left_fraction  = left - left_floor;
            const float right_fraction = right - right_ceil + 1.0f;
            const float first          = 0.5f * step * (1.0f - left_fraction) * (1.0f - left_fraction);
            const float last           = 0.5f * step * right_fraction * right_fraction;

            differences[left_column] += area * first;

            if (right_column == left_column + 2)
            {
                differences[left_column + 1] += area * (1.0f - first - last);
            }
            else
            {
                const float second = step * (1.5f - left_fraction);

                differences[left_column + 1] += area * (second - first);

                for (int column = left_column + 2; column < right_column - 1; ++column)
                {
                    differences[column] += area * step;
                }

                const float before_last = second + static_cast<float>(right_column - left_column - 3) * step;

                differences[right_column - 1] += area * (1.0f - before_last - last);
            }

            differences[right_column] += area * last;
        }

        x = next_x;
    }
}

void GlyphRasterizer::add_curve(const core::vec2& start, const core::vec2& control, const core::vec2& end)
{
    // How far the control point pulls the curve from the straight line between its ends, times 2.
    const core::vec2 pull         = start - control * 2.0f + end;
    const float      pull_squared = pull.x * pull.x + pull.y * pull.y;

    if (pull_squared < STRAIGHT_ENOUGH)
    {
        add_line(start, end);
        return;
    }

    // The error of a line shrinks with the square of the number of lines, so this many keeps it about even.
    const int lines = 1 + static_cast<int>(math::sqrt(math::sqrt(CURVE_TOLERANCE * pull_squared)));

    core::vec2 previous = start;

    for (int line = 1; line <= lines; ++line)
    {
        const float t       = static_cast<float>(line) / static_cast<float>(lines);
        const float t_other = 1.0f - t;

        const core::vec2 point = start * (t_other * t_other) + control * (2.0f * t_other * t) + end * (t * t);

        add_line(previous, point);
        previous = point;
    }
}

std::vector<std::byte> GlyphRasterizer::coverage() const
{
    std::vector<std::byte> pixels(static_cast<std::size_t>(m_width) * static_cast<std::size_t>(m_height));

    // Each row's differences add up to 0, so one running sum over the whole image works row after row.
    float sum = 0.0f;

    for (std::size_t index = 0; index < pixels.size(); ++index)
    {
        sum += m_differences[index];

        // Outlines going round the other way give negative coverage, and overlapping ones more than 1.
        const float covered = std::min(std::abs(sum), 1.0f);

        pixels[index] = static_cast<std::byte>(std::lround(covered * 255.0f));
    }

    return pixels;
}

core::vec2 GlyphRasterizer::inside(const core::vec2& point) const
{
    // The rightmost column stays free, since an edge adds to the pixel after the one it crosses.
    return { std::clamp(point.x, 0.0f, static_cast<float>(m_width - 1)), std::clamp(point.y, 0.0f, static_cast<float>(m_height)) };
}
