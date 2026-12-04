#include "geometry.hpp"

#include <utility>

Geometry::Geometry(std::vector<Vertex> vertices, std::vector<std::uint32_t> indices)
    : m_vertices(std::move(vertices))
    , m_indices(std::move(indices))
{
}

Geometry Geometry::cube()
{
    // Each corner's color matches its position, so every face shows a different gradient.
    std::vector<Vertex> vertices
    {
        { { -0.5f, -0.5f, -0.5f }, { 0.0f, 0.0f, 0.0f } },
        { {  0.5f, -0.5f, -0.5f }, { 1.0f, 0.0f, 0.0f } },
        { {  0.5f,  0.5f, -0.5f }, { 1.0f, 1.0f, 0.0f } },
        { { -0.5f,  0.5f, -0.5f }, { 0.0f, 1.0f, 0.0f } },
        { { -0.5f, -0.5f,  0.5f }, { 0.0f, 0.0f, 1.0f } },
        { {  0.5f, -0.5f,  0.5f }, { 1.0f, 0.0f, 1.0f } },
        { {  0.5f,  0.5f,  0.5f }, { 1.0f, 1.0f, 1.0f } },
        { { -0.5f,  0.5f,  0.5f }, { 0.0f, 1.0f, 1.0f } }
    };

    // Two triangles per face, counter-clockwise when seen from outside the cube.
    std::vector<std::uint32_t> indices
    {
        4, 5, 6,  6, 7, 4, // front  (+z)
        1, 0, 3,  3, 2, 1, // back   (-z)
        0, 4, 7,  7, 3, 0, // left   (-x)
        5, 1, 2,  2, 6, 5, // right  (+x)
        0, 1, 5,  5, 4, 0, // bottom (-y)
        7, 6, 2,  2, 3, 7  // top    (+y)
    };

    return Geometry { std::move(vertices), std::move(indices) };
}

const std::vector<Vertex>& Geometry::vertices() const
{
    return m_vertices;
}

const std::vector<std::uint32_t>& Geometry::indices() const
{
    return m_indices;
}
