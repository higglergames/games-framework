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

std::optional<RectanglePacker::packing> RectanglePacker::pack(const std::span<const rectangle> sizes, const int maximum_size)
{
    // Largest first, by their longer side, then their area.
    std::vector<std::size_t> order(sizes.size());

    std::iota(order.begin(), order.end(), std::size_t { 0 });

    std::ranges::stable_sort(order, std::ranges::greater { }, [&sizes](const std::size_t index)
    {
        const rectangle& size = sizes[index];

        return std::pair { std::max(size.width, size.height), std::int64_t { size.width } * size.height };
    });

    // The smallest size that could hold them all, then larger until they fit.
    std::int64_t area    = 0;
    int          widest  = 0;
    int          tallest = 0;

    for (const rectangle& size : sizes)
    {
        area   += std::int64_t { size.width } * size.height;
        widest  = std::max(widest, size.width);
        tallest = std::max(tallest, size.height);
    }

    // None can fit when one alone is larger than the most allowed, or all of them together cover more. Checked
    // first, so the area below never has to grow past it, where doubling a side would overflow.
    if (maximum_size < 1 || widest > maximum_size || tallest > maximum_size || area > std::int64_t { maximum_size } * maximum_size)
    {
        return std::nullopt;
    }

    packing result { .width = 1, .height = 1, .placements = std::vector<rectangle>(sizes.size()) };

    // Doubles the shorter side, or the width when square. Doesn't, and says so, when that would go past
    // maximum_size: the other side is at least as long, so there is no larger area within it.
    const auto grow = [&result, maximum_size]
    {
        int& side = result.width <= result.height ? result.width : result.height;

        if (side > maximum_size / 2)
        {
            return false;
        }

        side *= 2;

        return true;
    };

    while (std::int64_t { result.width } * result.height < area || result.width < widest || result.height < tallest)
    {
        if (!grow())
        {
            return std::nullopt;
        }
    }

    while (true)
    {
        RectanglePacker packer { result.width, result.height };

        const bool all_fit = std::ranges::all_of(order, [&](const std::size_t index)
        {
            const std::optional<rectangle> placed = packer.insert(sizes[index].width, sizes[index].height);

            if (placed)
            {
                result.placements[index] = *placed;
            }

            return placed.has_value();
        });

        if (all_fit)
        {
            return result;
        }

        if (!grow())
        {
            return std::nullopt;
        }
    }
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
