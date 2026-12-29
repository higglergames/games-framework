#include "geometry.hpp"

#include "math/constants.hpp"
#include "math/functions.hpp"

namespace
{
    // The fewest pieces around a circle, a triangle, and from pole to pole of a sphere.
    constexpr std::uint32_t MINIMUM_AROUND = 3;
    constexpr std::uint32_t MINIMUM_RINGS  = 2;

    // Throws if a shape is asked for in fewer pieces than it can be made of.
    void require_at_least(const std::uint32_t count, const std::uint32_t minimum, const std::string_view what)
    {
        if (count < minimum)
        {
            throw std::invalid_argument(std::format("A shape needs at least {} {}, not {}", minimum, what, count));
        }
    }
}

Geometry::Geometry(std::vector<vertex> vertices, std::vector<std::uint32_t> indices)
    : m_vertices(std::move(vertices))
    , m_indices(std::move(indices))
{
}

Geometry Geometry::cube()
{
    struct face
    {
        core::vec3 normal { };

        // Two directions along the face, with cross(right, up) == normal so the corners go
        // counter-clockwise when seen from outside the cube.
        core::vec3 right { };
        core::vec3 up    { };
    };

    constexpr face faces[]
    {
        { .normal = {  0.0f,  0.0f,  1.0f }, .right = {  1.0f, 0.0f,  0.0f }, .up = { 0.0f, 1.0f,  0.0f } }, // front  (+z)
        { .normal = {  0.0f,  0.0f, -1.0f }, .right = { -1.0f, 0.0f,  0.0f }, .up = { 0.0f, 1.0f,  0.0f } }, // back   (-z)
        { .normal = { -1.0f,  0.0f,  0.0f }, .right = {  0.0f, 0.0f,  1.0f }, .up = { 0.0f, 1.0f,  0.0f } }, // left   (-x)
        { .normal = {  1.0f,  0.0f,  0.0f }, .right = {  0.0f, 0.0f, -1.0f }, .up = { 0.0f, 1.0f,  0.0f } }, // right  (+x)
        { .normal = {  0.0f, -1.0f,  0.0f }, .right = {  1.0f, 0.0f,  0.0f }, .up = { 0.0f, 0.0f,  1.0f } }, // bottom (-y)
        { .normal = {  0.0f,  1.0f,  0.0f }, .right = {  1.0f, 0.0f,  0.0f }, .up = { 0.0f, 0.0f, -1.0f } }  // top    (+y)
    };

    std::vector<vertex>        vertices;
    std::vector<std::uint32_t> indices;

    for (const face& cube_face : faces)
    {
        const core::vec3 centre = cube_face.normal * 0.5f;
        const core::vec3 right  = cube_face.right  * 0.5f;
        const core::vec3 up     = cube_face.up     * 0.5f;

        const auto first = static_cast<std::uint32_t>(vertices.size());

        vertices.push_back({ .position = centre - right - up, .normal = cube_face.normal });
        vertices.push_back({ .position = centre + right - up, .normal = cube_face.normal });
        vertices.push_back({ .position = centre + right + up, .normal = cube_face.normal });
        vertices.push_back({ .position = centre - right + up, .normal = cube_face.normal });

        // Two triangles per face.
        indices.insert(indices.end(), { first, first + 1, first + 2, first + 2, first + 3, first });
    }

    return Geometry { std::move(vertices), std::move(indices) };
}

Geometry Geometry::box_edges()
{
    // Corner i has x from bit 0, y from bit 1 and z from bit 2 of i.
    std::vector<vertex> vertices;

    for (std::uint32_t corner = 0; corner < 8; ++corner)
    {
        const core::vec3 position
        {
            static_cast<float>(corner & 1),
            static_cast<float>((corner >> 1) & 1),
            static_cast<float>((corner >> 2) & 1)
        };

        // Zero, since lines aren't lit.
        vertices.push_back({ .position = position, .normal = { } });
    }

    std::vector<std::uint32_t> indices
    {
        0, 1,  2, 3,  4, 5,  6, 7, // along x
        0, 2,  1, 3,  4, 6,  5, 7, // along y
        0, 4,  1, 5,  2, 6,  3, 7  // along z
    };

    return { std::move(vertices), std::move(indices) };
}

Geometry Geometry::arrow(const std::uint32_t segments)
{
    constexpr float SHAFT_RADIUS = 0.008f;
    constexpr float HEAD_RADIUS  = 0.04f;

    // Where the shaft ends and the head starts.
    constexpr float HEAD_START = 0.82f;

    // The cone's side leans in by HEAD_RADIUS over a height of 1 - HEAD_START, so its normal leans up by the
    // same ratio the other way.
    const core::vec3 cone_normal = core::vec3 { 1.0f - HEAD_START, HEAD_RADIUS, 0.0f }.normalized();

    // From the tip down. Points at the same place with different normals give sharp edges; the band between
    // them has no area.
    const std::vector<profile_point> profile
    {
        { .radius = 0.0f,         .height = 1.0f,       .normal_out = cone_normal.x, .normal_up = cone_normal.y }, // tip
        { .radius = HEAD_RADIUS,  .height = HEAD_START, .normal_out = cone_normal.x, .normal_up = cone_normal.y }, // cone's side
        { .radius = HEAD_RADIUS,  .height = HEAD_START, .normal_out = 0.0f,          .normal_up = -1.0f         }, // cone's base
        { .radius = SHAFT_RADIUS, .height = HEAD_START, .normal_out = 0.0f,          .normal_up = -1.0f         },
        { .radius = SHAFT_RADIUS, .height = HEAD_START, .normal_out = 1.0f,          .normal_up = 0.0f          }, // shaft
        { .radius = SHAFT_RADIUS, .height = 0.0f,       .normal_out = 1.0f,          .normal_up = 0.0f          }
    };

    return lathe(profile, segments);
}

Geometry Geometry::ring(const std::uint32_t segments, const std::uint32_t sides)
{
    require_at_least(sides, MINIMUM_AROUND, "sides");

    constexpr float TUBE_RADIUS = 0.006f;

    // A small circle around the ring's line, starting on its outside and going down first, so the outside goes
    // from top to bottom. It ends where it started, closing the tube.
    std::vector<profile_point> profile;

    for (std::uint32_t side = 0; side <= sides; ++side)
    {
        const float angle  = 2.0f * math::pi * static_cast<float>(side) / static_cast<float>(sides);
        const float cosine = math::cos(angle);
        const float sine   = math::sin(angle);

        profile.push_back({ .radius = 1.0f + TUBE_RADIUS * cosine, .height = -TUBE_RADIUS * sine, .normal_out = cosine, .normal_up = -sine });
    }

    return lathe(profile, segments);
}

Geometry Geometry::sphere(const std::uint32_t segments, const std::uint32_t rings)
{
    require_at_least(segments, MINIMUM_AROUND, "segments");
    require_at_least(rings, MINIMUM_RINGS, "rings");

    std::vector<vertex>        vertices;
    std::vector<std::uint32_t> indices;

    // One row of vertices per ring edge, from the top pole down to the bottom pole. Each row has one vertex
    // more than there are segments: the first and last sit at the same place, closing the seam.
    for (std::uint32_t ring = 0; ring <= rings; ++ring)
    {
        const float polar_angle = math::pi * static_cast<float>(ring) / static_cast<float>(rings);
        const float y           = math::cos(polar_angle);
        const float row_radius  = math::sin(polar_angle);

        for (std::uint32_t segment = 0; segment <= segments; ++segment)
        {
            const float angle = 2.0f * math::pi * static_cast<float>(segment) / static_cast<float>(segments);

            // On a sphere centred on the origin the normal points straight out from the centre.
            const core::vec3 normal { row_radius * math::sin(angle), y, row_radius * math::cos(angle) };

            vertices.push_back({ .position = normal * 0.5f, .normal = normal });
        }
    }

    const std::uint32_t row_length = segments + 1;

    for (std::uint32_t ring = 0; ring < rings; ++ring)
    {
        for (std::uint32_t segment = 0; segment < segments; ++segment)
        {
            const std::uint32_t top_left     = ring * row_length + segment;
            const std::uint32_t bottom_left  = top_left + row_length;
            const std::uint32_t bottom_right = bottom_left + 1;
            const std::uint32_t top_right    = top_left + 1;

            // Two triangles per quad, counter-clockwise when seen from outside.
            indices.insert(indices.end(), { top_left, bottom_left, bottom_right, bottom_right, top_right, top_left });
        }
    }

    return Geometry { std::move(vertices), std::move(indices) };
}

Geometry Geometry::lathe(const std::vector<profile_point>& profile, const std::uint32_t segments)
{
    // For the arrow and the ring.
    require_at_least(segments, MINIMUM_AROUND, "segments");

    std::vector<vertex>        vertices;
    std::vector<std::uint32_t> indices;

    // One row of vertices per outline point. Each row has one vertex more than there are segments: the first
    // and last sit at the same place, closing the seam.
    for (const profile_point& point : profile)
    {
        for (std::uint32_t segment = 0; segment <= segments; ++segment)
        {
            const float      angle = 2.0f * math::pi * static_cast<float>(segment) / static_cast<float>(segments);
            const core::vec3 out { math::sin(angle), 0.0f, math::cos(angle) };

            vertices.push_back(
            {
                .position = out * point.radius + core::vec3 { 0.0f, point.height, 0.0f },
                .normal   = out * point.normal_out + core::vec3 { 0.0f, point.normal_up, 0.0f }
            });
        }
    }

    const std::uint32_t row_length = segments + 1;

    for (std::uint32_t row = 0; row + 1 < profile.size(); ++row)
    {
        for (std::uint32_t segment = 0; segment < segments; ++segment)
        {
            const std::uint32_t top_left     = row * row_length + segment;
            const std::uint32_t bottom_left  = top_left + row_length;
            const std::uint32_t bottom_right = bottom_left + 1;
            const std::uint32_t top_right    = top_left + 1;

            // Two triangles per quad, counter-clockwise when seen from outside, as in sphere.
            indices.insert(indices.end(), { top_left, bottom_left, bottom_right, bottom_right, top_right, top_left });
        }
    }

    return Geometry { std::move(vertices), std::move(indices) };
}

Geometry Geometry::transformed(const math::mat4& matrix) const
{
    const math::mat4 normal_matrix = matrix.normal_matrix();

    std::vector<vertex> vertices;
    vertices.reserve(m_vertices.size());

    for (const vertex& original : m_vertices)
    {
        vertices.push_back({ matrix.transform_point(original.position), normal_matrix.transform_direction(original.normal).normalized() });
    }

    std::vector<std::uint32_t> indices = m_indices;

    // A mirroring matrix turns the triangles' corners clockwise as seen from outside, so back-face culling would
    // remove them. Swapping two corners of each puts them back counter-clockwise, which the normals, turned
    // outwards by the normal matrix, already agree with.
    if (matrix.mirrors())
    {
        for (std::size_t first = 0; first + 2 < indices.size(); first += 3)
        {
            std::swap(indices[first + 1], indices[first + 2]);
        }
    }

    return { std::move(vertices), std::move(indices) };
}

const std::vector<vertex>& Geometry::vertices() const
{
    return m_vertices;
}

const std::vector<std::uint32_t>& Geometry::indices() const
{
    return m_indices;
}
