#include "rectangle_packer.hpp"

int RectanglePacker::rectangle::right() const
{
    return x + width;
}

int RectanglePacker::rectangle::bottom() const
{
    return y + height;
}

bool RectanglePacker::rectangle::overlaps(const rectangle& other) const
{
    return x < other.right() && other.x < right() && y < other.bottom() && other.y < bottom();
}

bool RectanglePacker::rectangle::contains(const rectangle& other) const
{
    return other.x >= x && other.y >= y && other.right() <= right() && other.bottom() <= bottom();
}

RectanglePacker::RectanglePacker(const int width, const int height)
    : m_empty { rectangle { .width = width, .height = height } }
{
    if (width < 0 || height < 0)
    {
        throw std::runtime_error(std::format("A packing area can't be {} x {} pixels", width, height));
    }
}

std::optional<RectanglePacker::rectangle> RectanglePacker::insert(const int width, const int height)
{
    if (width < 0 || height < 0)
    {
        throw std::runtime_error(std::format("A {} x {} rectangle can't be placed", width, height));
    }

    const rectangle* best { };

    // The space left along the shorter side, then along the longer one, of the best empty rectangle so far.
    std::pair best_fit { std::numeric_limits<int>::max(), std::numeric_limits<int>::max() };

    for (const rectangle& empty : m_empty)
    {
        if (empty.width < width || empty.height < height)
        {
            continue;
        }

        const int space_across = empty.width - width;
        const int space_down   = empty.height - height;

        if (const std::pair fit { std::min(space_across, space_down), std::max(space_across, space_down) }; fit < best_fit)
        {
            best     = &empty;
            best_fit = fit;
        }
    }

    if (best == nullptr)
    {
        return std::nullopt;
    }

    const rectangle used { .x = best->x, .y = best->y, .width = width, .height = height };

    // Nothing is in the way of an empty rectangle.
    if (width > 0 && height > 0)
    {
        split_empty_rectangles(used);
        remove_contained_rectangles();
    }

    return used;
}

void RectanglePacker::split_empty_rectangles(const rectangle& used)
{
    std::vector<rectangle> kept;

    for (const rectangle& empty : m_empty)
    {
        if (!empty.overlaps(used))
        {
            kept.push_back(empty);
            continue;
        }

        // The parts left, right, above and below the used rectangle, each as wide or tall as the empty one.
        if (used.x > empty.x)
        {
            kept.push_back({ .x = empty.x, .y = empty.y, .width = used.x - empty.x, .height = empty.height });
        }

        if (used.right() < empty.right())
        {
            kept.push_back({ .x = used.right(), .y = empty.y, .width = empty.right() - used.right(), .height = empty.height });
        }

        if (used.y > empty.y)
        {
            kept.push_back({ .x = empty.x, .y = empty.y, .width = empty.width, .height = used.y - empty.y });
        }

        if (used.bottom() < empty.bottom())
        {
            kept.push_back({ .x = empty.x, .y = used.bottom(), .width = empty.width, .height = empty.bottom() - used.bottom() });
        }
    }

    m_empty = std::move(kept);
}

void RectanglePacker::remove_contained_rectangles()
{
    std::vector<bool> removed(m_empty.size());

    for (std::size_t first = 0; first < m_empty.size(); ++first)
    {
        for (std::size_t second = first + 1; second < m_empty.size() && !removed[first]; ++second)
        {
            if (removed[second])
            {
                continue;
            }

            // When both are the same rectangle, only the first one goes.
            if (m_empty[second].contains(m_empty[first]))
            {
                removed[first] = true;
            }
            else if (m_empty[first].contains(m_empty[second]))
            {
                removed[second] = true;
            }
        }
    }

    std::vector<rectangle> kept;

    for (std::size_t index = 0; index < m_empty.size(); ++index)
    {
        if (!removed[index])
        {
            kept.push_back(m_empty[index]);
        }
    }

    m_empty = std::move(kept);
}
