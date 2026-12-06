#pragma once

#include "mathematics/vec3.hpp"

struct vertex
{
    math::vec3 position;

    // Points away from the surface, length 1. Used for lighting.
    math::vec3 normal;
};

// The vertex buffer is read as tightly packed floats: 3 for the position, then 3 for the normal.
static_assert(sizeof(vertex) == 6 * sizeof(float));

// TODO make this a template over the vertex and index types once there is a second vertex type (for example one
//      with texture coordinates). Mesh then has to read each vertex type's attribute layout instead of its fixed
//      position and normal, and the Renderer has to draw with the matching index type.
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
