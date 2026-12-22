#pragma once

#include "mathematics/mat4.hpp"
#include "mathematics/vec3.hpp"

// TODO move this into a separate file
struct vertex
{
    math::vec3 position { };

    // Points away from the surface, length 1. Used for lighting.
    math::vec3 normal { };
};

// The vertex buffer is read as tightly packed floats: 3 for the position, then 3 for the normal.
static_assert(sizeof(vertex) == 6 * sizeof(float));

// TODO make this a template over the vertex and index types once there is a second vertex type (for example one
//      with texture coordinates). Mesh then has to read each vertex type's attribute layout instead of its fixed
//      position and normal, and the Renderer has to draw with the matching index type.
// Vertices and the indices that join them into triangles (or lines, for box_edges), kept in memory until they
// are uploaded as a Mesh.
class Geometry
{
public:
    Geometry(std::vector<vertex> vertices, std::vector<std::uint32_t> indices);

    // A cube of size 1 centred on the origin. Each face has its own 4 vertices, so its corners can carry
    // the face's normal.
    [[nodiscard]] static Geometry cube();

    // The shapes below throw std::invalid_argument for fewer pieces than make a solid: at least 3 segments or
    // sides around a circle, and 2 rings from pole to pole. Fewer would divide by zero or make a flat shape.

    // A sphere of diameter 1 centred on the origin, made of segments slices around the y axis and rings
    // bands from top to bottom. More of either makes it rounder.
    [[nodiscard]] static Geometry sphere(std::uint32_t segments, std::uint32_t rings);

    // The 12 edges of a box from (0, 0, 0) to (1, 1, 1), as pairs of indices to draw as lines. The normals are
    // zero, since lines aren't lit.
    [[nodiscard]] static Geometry box_edges();

    // An arrow along the y axis from the origin to (0, 1, 0): a thin shaft with a cone as its head, each made of
    // segments sides around the axis.
    [[nodiscard]] static Geometry arrow(std::uint32_t segments);

    // A thin ring of radius 1 around the y axis, lying in the xz plane: a tube that goes segments steps around
    // the ring and sides steps around itself.
    [[nodiscard]] static Geometry ring(std::uint32_t segments, std::uint32_t sides);

    // A copy moved, turned or scaled by matrix, with its normals turned to match, such as to put a small sphere
    // on a larger one when making a shape from several. A mirroring matrix also has its triangles' corners
    // reversed, so they still go counter-clockwise seen from outside. Don't mirror lines, such as box_edges: their
    // indices go in pairs, so reversing them as triangles would join the wrong points.
    [[nodiscard]] Geometry transformed(const math::mat4& matrix) const;

    [[nodiscard]] const std::vector<vertex>&        vertices() const;
    [[nodiscard]] const std::vector<std::uint32_t>& indices() const;

private:
    // A point of an outline turned around the y axis: how far it is from the axis and how high it is, and its
    // normal split into the part pointing away from the axis and the part along it.
    struct profile_point
    {
        float radius     { };
        float height     { };
        float normal_out { };
        float normal_up  { };
    };

    // Turns the outline around the y axis in segments steps. Each point is joined to the next one by a band
    // of quads, which face outwards when the outline goes from top to bottom on the outside of the shape.
    [[nodiscard]] static Geometry lathe(const std::vector<profile_point>& profile, std::uint32_t segments);

    std::vector<vertex>        m_vertices;
    std::vector<std::uint32_t> m_indices;
};
