#pragma once

#include <array>
#include <cstdint>
#include <vector>

struct Vertex
{
    std::array<float, 3> position;
    std::array<float, 3> color;
};

// Vertices and the indices that join them into triangles, kept in memory until they are uploaded as a Mesh.
class Geometry
{
public:
    Geometry(std::vector<Vertex> vertices, std::vector<std::uint32_t> indices);

    // A cube of size 1 centred on the origin, with a color at each corner.
    [[nodiscard]] static Geometry cube();

    [[nodiscard]] const std::vector<Vertex>&        vertices() const;
    [[nodiscard]] const std::vector<std::uint32_t>& indices() const;

private:
    std::vector<Vertex>        m_vertices;
    std::vector<std::uint32_t> m_indices;
};
