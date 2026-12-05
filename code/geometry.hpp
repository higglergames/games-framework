#pragma once

#include "color_rgb.hpp"
#include "vec3.hpp"

struct vertex
{
    vec3      position;
    color_rgb color;
};

// The vertex buffer is read as tightly packed floats: 3 for the position, then 3 for the color.
static_assert(sizeof(vertex) == 6 * sizeof(float));

// Vertices and the indices that join them into triangles, kept in memory until they are uploaded as a Mesh.
class Geometry
{
public:
    Geometry(std::vector<vertex> vertices, std::vector<std::uint32_t> indices);

    // A cube of size 1 centred on the origin, with a color at each corner.
    [[nodiscard]] static Geometry cube();

    [[nodiscard]] const std::vector<vertex>&        vertices() const;
    [[nodiscard]] const std::vector<std::uint32_t>& indices() const;

private:
    std::vector<vertex>        m_vertices;
    std::vector<std::uint32_t> m_indices;
};
