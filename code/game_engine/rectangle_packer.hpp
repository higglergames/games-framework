#pragma once

// Places rectangles without overlaps inside a larger one, such as images in an atlas texture, one at a time.
//
// It keeps every largest empty rectangle left (MaxRects), which may overlap each other, and puts each new
// rectangle in the one it fits most snugly: the one that leaves the least space along its shorter side. Placing
// the largest rectangles first packs best.
class RectanglePacker
{
public:
    // TODO extract this into the mathematics module - seems reusable
    // TODO make it template maybe? to be used with int and float as well?
    // In pixels, from the top left corner.
    struct rectangle
    {
        [[nodiscard]] int  right() const;
        [[nodiscard]] int bottom() const;

        [[nodiscard]] bool overlaps(const rectangle& other) const;
        [[nodiscard]] bool contains(const rectangle& other) const;

        // TODO use int32_t?
        int x      { };
        int y      { };
        int width  { };
        int height { };
    };

    // Where pack put each rectangle, and the area it put them in.
    struct packing
    {
        int width  { };
        int height { };

        // In the order of the sizes given to pack, each with the size it was given.
        std::vector<rectangle> placements;
    };

    // Places rectangles of these sizes, largest first, in the smallest area of power of two sides they fit in:
    // starting from one that could hold their total area, and wider than tall when not square. Nothing if they
    // don't fit in maximum_size x maximum_size.
    [[nodiscard]] static std::optional<packing> pack(std::span<const rectangle> sizes, int maximum_size);

    // An empty area this many pixels wide and tall.
    RectanglePacker(int width, int height);

    // Where a rectangle of this size goes, or nothing if it no longer fits anywhere. Throws if a side is
    // negative.
    [[nodiscard]] std::optional<rectangle> insert(int width, int height);

private:
    // Splits each empty rectangle the new one overlaps into the up to 4 largest empty rectangles around it.
    void split_empty_rectangles(const rectangle& used);

    // Drops empty rectangles that lie inside another one, since anything that fits them fits the other.
    void remove_contained_rectangles();

    std::vector<rectangle> m_empty;
};
