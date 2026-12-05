#pragma once

#include "vec3.hpp"

struct vertex
{
    vec3 position;

    // Points away from the surface, length 1. Used for lighting.
    vec3 normal;
};

// The vertex buffer is read as tightly packed floats: 3 for the position, then 3 for the normal.
static_assert(sizeof(vertex) == 6 * sizeof(float));

// Vertices and the indices that join them into triangles, kept in memory until they are uploaded as a Mesh.
class Geometry
{
public:
    Geometry(std::vector<vertex> vertices, std::vector<std::uint32_t> indices);

    // A cube of size 1 centred on the origin. Each face has its own 4 vertices, so its corners can carry
    // the face's normal.
    [[nodiscard]] static Geometry cube();

    // A sphere of diameter 1 centred on the origin, made of segments slices around the y axis and rings
    // bands from top to bottom. More of either makes it rounder.
    [[nodiscard]] static Geometry sphere(std::uint32_t segments, std::uint32_t rings);

    [[nodiscard]] const std::vector<vertex>&        vertices() const;
    [[nodiscard]] const std::vector<std::uint32_t>& indices() const;

private:
    std::vector<vertex>        m_vertices;
    std::vector<std::uint32_t> m_indices;
};
