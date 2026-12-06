#include "obj_file.hpp"

#include "line_parser.hpp"

namespace
{
    // The vertices and triangles of one part, built up face by face.
    class PartBuilder
    {
    public:
        explicit PartBuilder(std::string material_name)
            : m_material_name(std::move(material_name))
        {
        }

        // The index of the vertex for this position and normal, adding the vertex if this pair hasn't been
        // seen yet. normal is nullopt for corners without a normal.
        [[nodiscard]] std::uint32_t vertex_index(const std::size_t position_index, const math::vec3& position, const std::optional<std::size_t> normal_index, const math::vec3& normal)
        {
            // Normal 0 in the key stands for "no normal", so real normals are stored one higher.
            const std::uint64_t key = (static_cast<std::uint64_t>(position_index) << 32) | (normal_index ? *normal_index + 1 : 0);

            if (const auto found = m_vertex_lookup.find(key); found != m_vertex_lookup.end())
            {
                return found->second;
            }

            const auto index = static_cast<std::uint32_t>(m_vertices.size());

            m_vertices.push_back({ .position = position, .normal = normal_index ? normal : math::vec3 { } });
            m_needs_normal.push_back(!normal_index);
            m_vertex_lookup.emplace(key, index);

            return index;
        }

        void add_triangle(const std::uint32_t a, const std::uint32_t b, const std::uint32_t c)
        {
            m_indices.insert(m_indices.end(), { a, b, c });
        }

        [[nodiscard]] bool empty() const
        {
            return m_indices.empty();
        }

        [[nodiscard]] ObjFile::part build()
        {
            compute_missing_normals();

            return { .material_name = std::move(m_material_name), .geometry = Geometry { std::move(m_vertices), std::move(m_indices) } };
        }

    private:
        // Gives each vertex without a normal the average of the normals of the triangles around it, each
        // weighted by the triangle's angle at that vertex. Weighting by angle keeps the result the same however
        // the faces were split into triangles.
        void compute_missing_normals()
        {
            for (std::size_t index = 0; index + 2 < m_indices.size(); index += 3)
            {
                const std::array<std::uint32_t, 3> corners { m_indices[index], m_indices[index + 1], m_indices[index + 2] };

                const math::vec3& a = m_vertices[corners[0]].position;
                const math::vec3& b = m_vertices[corners[1]].position;
                const math::vec3& c = m_vertices[corners[2]].position;

                const math::vec3 face_normal = math::vec3::cross(b - a, c - a).normalized();

                for (std::size_t corner = 0; corner < 3; ++corner)
                {
                    const std::uint32_t vertex_index = corners[corner];

                    if (!m_needs_normal[vertex_index])
                    {
                        continue;
                    }

                    const math::vec3& here     = m_vertices[vertex_index].position;
                    const math::vec3  to_next  = (m_vertices[corners[(corner + 1) % 3]].position - here).normalized();
                    const math::vec3  to_other = (m_vertices[corners[(corner + 2) % 3]].position - here).normalized();

                    const float angle = std::acos(std::clamp(math::vec3::dot(to_next, to_other), -1.0f, 1.0f));

                    m_vertices[vertex_index].normal = m_vertices[vertex_index].normal + face_normal * angle;
                }
            }

            for (std::size_t index = 0; index < m_vertices.size(); ++index)
            {
                if (m_needs_normal[index])
                {
                    m_vertices[index].normal = m_vertices[index].normal.normalized();
                }
            }
        }

        std::string m_material_name;

        std::vector<vertex>        m_vertices;
        std::vector<std::uint32_t> m_indices;
        std::vector<bool>          m_needs_normal;

        // Each position and normal pair already made into a vertex, and that vertex's index.
        std::unordered_map<std::uint64_t, std::uint32_t> m_vertex_lookup;
    };

    // Reads an OBJ file's text into one PartBuilder per material.
    class ObjParser final : public LineParser
    {
    public:
        explicit ObjParser(const TextFile& file)
            : LineParser(file.path())
        {
            parse(file.content());
        }

        [[nodiscard]] std::vector<ObjFile::part> parts()
        {
            std::vector<ObjFile::part> parts;

            for (PartBuilder& builder : m_builders)
            {
                // A usemtl with no faces after it gives an empty part.
                if (!builder.empty())
                {
                    parts.push_back(builder.build());
                }
            }

            return parts;
        }

        [[nodiscard]] std::vector<std::filesystem::path> material_libraries() const
        {
            return m_material_libraries;
        }

        [[nodiscard]] std::vector<collision_box> collision_boxes() const
        {
            std::vector<collision_box> boxes = m_collision_boxes;

            // The last object can't have been reused by a later o, so it may still have no faces.
            if (!boxes.empty() && m_box_empty)
            {
                boxes.pop_back();
            }

            return boxes;
        }

    private:
        void parse_line(std::string_view line) override
        {
            const std::string_view keyword = take_word(line);

            if (keyword == "v")
            {
                // Positions can have more numbers (w, or a vertex color), which are skipped.
                m_positions.push_back(take_vec3(line));
            }
            else if (keyword == "vn")
            {
                m_normals.push_back(take_vec3(line));
            }
            else if (keyword == "f")
            {
                parse_face(line);
            }
            else if (keyword == "usemtl")
            {
                use_material(std::string { trim(line) });
            }
            else if (keyword == "mtllib")
            {
                m_material_libraries.push_back(path().parent_path() / trim(line));
            }
            else if (keyword == "o")
            {
                start_object(std::string { trim(line) });
            }

            // Anything else (vt, g, s, ...) isn't used yet.
        }

        void parse_face(std::string_view text)
        {
            if (m_current_builder == nullptr)
            {
                use_material({ });
            }

            std::vector<std::uint32_t> corners;

            for (std::string_view corner = take_word(text); !corner.empty(); corner = take_word(text))
            {
                corners.push_back(corner_vertex(corner));
            }

            if (corners.size() < 3)
            {
                fail("A face needs at least 3 corners");
            }

            // A fan of triangles from the first corner.
            for (std::size_t corner = 1; corner + 1 < corners.size(); ++corner)
            {
                m_current_builder->add_triangle(corners[0], corners[corner], corners[corner + 1]);
            }
        }

        // The vertex index for a corner such as 3, 3/1, 3//2 or 3/1/2.
        [[nodiscard]] std::uint32_t corner_vertex(const std::string_view corner)
        {
            const std::size_t first_slash  = corner.find('/');
            const std::size_t second_slash = first_slash == std::string_view::npos ? std::string_view::npos : corner.find('/', first_slash + 1);

            const std::size_t position = resolve_index(corner.substr(0, first_slash), m_positions.size(), "position");

            include_in_box(m_positions[position]);

            std::optional<std::size_t> normal;

            if (second_slash != std::string_view::npos && second_slash + 1 < corner.size())
            {
                normal = resolve_index(corner.substr(second_slash + 1), m_normals.size(), "normal");
            }

            return m_current_builder->vertex_index(position, m_positions[position], normal, normal ? m_normals[*normal] : math::vec3 { });
        }

        // Turns an OBJ index, counted from 1 or from the end when negative, into an index counted from 0.
        [[nodiscard]] std::size_t resolve_index(const std::string_view text, const std::size_t count, const std::string_view kind) const
        {
            long long index { };

            if (const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), index); error != std::errc { } || end != text.data() + text.size())
            {
                fail(std::format("'{}' is not a valid {} index", text, kind));
            }

            const long long resolved = index < 0 ? static_cast<long long>(count) + index : index - 1;

            if (index == 0 || resolved < 0 || resolved >= static_cast<long long>(count))
            {
                fail(std::format("The {} index {} is out of range, there are {} so far", kind, index, count));
            }

            return static_cast<std::size_t>(resolved);
        }

        // Makes the faces that follow go into this material's part. A material used again later adds to its
        // existing part.
        void use_material(std::string name)
        {
            auto found = m_builder_lookup.find(name);

            if (found == m_builder_lookup.end())
            {
                found = m_builder_lookup.emplace(name, m_builders.size()).first;
                m_builders.emplace_back(std::move(name));
            }

            m_current_builder = &m_builders[found->second];
        }

        // Starts the box for a new object. An object without faces is replaced by the next one.
        void start_object(std::string name)
        {
            if (!m_collision_boxes.empty() && m_box_empty)
            {
                m_collision_boxes.back().name = std::move(name);
                return;
            }

            m_collision_boxes.push_back({ .name = std::move(name) });
            m_box_empty = true;
        }

        // Grows the current object's box to hold point.
        void include_in_box(const math::vec3& point)
        {
            if (m_collision_boxes.empty())
            {
                start_object({ });
            }

            math::aabb& bounds = m_collision_boxes.back().bounds;

            if (m_box_empty)
            {
                bounds      = { .minimum = point, .maximum = point };
                m_box_empty = false;
            }
            else
            {
                bounds.include(point);
            }
        }

        std::vector<math::vec3> m_positions;
        std::vector<math::vec3> m_normals;

        // A deque, so m_current_builder stays valid when more builders are added.
        std::deque<PartBuilder>                      m_builders;
        std::unordered_map<std::string, std::size_t> m_builder_lookup;
        PartBuilder*                                 m_current_builder { };

        std::vector<std::filesystem::path> m_material_libraries;

        // The current object is the last one. Its box has no size until its first face, so it starts empty.
        std::vector<collision_box> m_collision_boxes;
        bool                       m_box_empty { };
    };
}

ObjFile::ObjFile(const TextFile& file)
{
    ObjParser parser { file };

    m_parts              = parser.parts();
    m_material_libraries = parser.material_libraries();
    m_collision_boxes    = parser.collision_boxes();
}

const std::vector<ObjFile::part>& ObjFile::parts() const
{
    return m_parts;
}

const std::vector<std::filesystem::path>& ObjFile::material_libraries() const
{
    return m_material_libraries;
}

const std::vector<collision_box>& ObjFile::collision_boxes() const
{
    return m_collision_boxes;
}
