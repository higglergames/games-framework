#include "obj_file.hpp"

#include "line_parser.hpp"
#include "utf8.hpp"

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
            m_position_indices.push_back(position_index);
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

        // Adds the normal of each triangle to the sums of the positions at its corners that have no normal, each
        // weighted by the triangle's angle at that corner. Weighting by angle keeps the result the same however
        // the faces were split into triangles. The sums are kept by the position's index in the file, so the
        // object's parts add to the same sums.
        void add_missing_normals(std::unordered_map<std::size_t, math::vec3>& sums) const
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

                    math::vec3& sum = sums.try_emplace(m_position_indices[vertex_index], math::vec3 { }).first->second;

                    sum = sum + face_normal * angle;
                }
            }
        }

        // Gives each vertex without a normal the average of the normals around its position, from the sums
        // add_missing_normals made for every part of the object.
        [[nodiscard]] ObjFile::part build(const std::unordered_map<std::size_t, math::vec3>& sums)
        {
            for (std::size_t index = 0; index < m_vertices.size(); ++index)
            {
                if (m_needs_normal[index])
                {
                    m_vertices[index].normal = sums.at(m_position_indices[index]).normalized();
                }
            }

            return { .material_name = std::move(m_material_name), .geometry = Geometry { std::move(m_vertices), std::move(m_indices) } };
        }

    private:
        std::string m_material_name;

        std::vector<vertex>        m_vertices;
        std::vector<std::uint32_t> m_indices;
        std::vector<bool>          m_needs_normal;

        // Each vertex's position's index in the file, which its parts share.
        std::vector<std::size_t> m_position_indices;

        // Each position and normal pair already made into a vertex, and that vertex's index.
        std::unordered_map<std::uint64_t, std::uint32_t> m_vertex_lookup;
    };

    // One object's parts, one per material, and the box around its faces.
    class ObjectBuilder
    {
    public:
        explicit ObjectBuilder(std::string name)
            : m_name(std::move(name))
        {
        }

        void rename(std::string name)
        {
            m_name = std::move(name);
        }

        // The part for faces with this material, started the first time the object uses the material.
        [[nodiscard]] PartBuilder& part_for(const std::string& material_name)
        {
            auto found = m_part_lookup.find(material_name);

            if (found == m_part_lookup.end())
            {
                found = m_part_lookup.emplace(material_name, m_parts.size()).first;
                m_parts.emplace_back(material_name);
            }

            return m_parts[found->second];
        }

        // Grows the box to hold point, a corner of one of the object's faces.
        void include(const math::vec3& point)
        {
            if (m_empty)
            {
                m_bounds = { .minimum = point, .maximum = point };
                m_empty  = false;
            }
            else
            {
                m_bounds.include(point);
            }
        }

        // True until the object has a face.
        [[nodiscard]] bool empty() const
        {
            return m_empty;
        }

        [[nodiscard]] ObjFile::object build()
        {
            ObjFile::object object { .name = std::move(m_name), .bounds = m_bounds };

            // Normals that the file doesn't give are averaged over the whole object, so a smooth surface stays
            // smooth where it changes material.
            std::unordered_map<std::size_t, math::vec3> sums;

            for (const PartBuilder& builder : m_parts)
            {
                builder.add_missing_normals(sums);
            }

            for (PartBuilder& builder : m_parts)
            {
                if (!builder.empty())
                {
                    object.parts.push_back(builder.build(sums));
                }
            }

            return object;
        }

    private:
        std::string m_name;

        // Has no size until the first face, so it starts empty.
        math::aabb m_bounds;
        bool       m_empty { true };

        // A deque, so a part handed out by part_for stays valid when more parts are added.
        std::deque<PartBuilder>                      m_parts;
        std::unordered_map<std::string, std::size_t> m_part_lookup;
    };

    // Reads an OBJ file's text into one ObjectBuilder per object.
    class ObjParser final : public LineParser
    {
    public:
        explicit ObjParser(const TextFile& file)
            : LineParser(file.path())
        {
            parse(file.content());
        }

        [[nodiscard]] std::vector<ObjFile::object> objects()
        {
            std::vector<ObjFile::object> objects;

            for (ObjectBuilder& builder : m_objects)
            {
                // The last object can't have been replaced by a later o, so it may still have no faces.
                if (!builder.empty())
                {
                    objects.push_back(builder.build());
                }
            }

            return objects;
        }

        // Takes the libraries out of a parser that is done with, rather than copying them.
        [[nodiscard]] std::vector<std::filesystem::path> material_libraries() &&
        {
            return std::move(m_material_libraries);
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
                m_material_name = trim(line);
            }
            else if (keyword == "mtllib")
            {
                m_material_libraries.push_back(path().parent_path() / Utf8::to_path(trim(line)));
            }
            else if (keyword == "o")
            {
                start_object(std::string { trim(line) });
            }

            // Anything else (vt, g, s, ...) isn't used yet.
        }

        void parse_face(std::string_view text)
        {
            // Faces before the first o go into an object with an empty name.
            if (m_objects.empty())
            {
                start_object({ });
            }

            ObjectBuilder& object = m_objects.back();
            PartBuilder&   part   = object.part_for(m_material_name);

            std::vector<std::uint32_t> corners;

            for (std::string_view corner = take_word(text); !corner.empty(); corner = take_word(text))
            {
                corners.push_back(corner_vertex(corner, object, part));
            }

            if (corners.size() < 3)
            {
                fail("A face needs at least 3 corners");
            }

            // A fan of triangles from the first corner.
            for (std::size_t corner = 1; corner + 1 < corners.size(); ++corner)
            {
                part.add_triangle(corners[0], corners[corner], corners[corner + 1]);
            }
        }

        // The vertex index in part for a corner such as 3, 3/1, 3//2 or 3/1/2, also growing the object's box to
        // hold it.
        [[nodiscard]] std::uint32_t corner_vertex(const std::string_view corner, ObjectBuilder& object, PartBuilder& part)
        {
            const std::size_t first_slash  = corner.find('/');
            const std::size_t second_slash = first_slash == std::string_view::npos ? std::string_view::npos : corner.find('/', first_slash + 1);

            const std::size_t position = resolve_index(corner.substr(0, first_slash), m_positions.size(), "position");

            object.include(m_positions[position]);

            std::optional<std::size_t> normal;

            if (second_slash != std::string_view::npos && second_slash + 1 < corner.size())
            {
                normal = resolve_index(corner.substr(second_slash + 1), m_normals.size(), "normal");
            }

            return part.vertex_index(position, m_positions[position], normal, normal ? m_normals[*normal] : math::vec3 { });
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

        // Makes the faces that follow go into a new object. An object without faces is replaced by the next one.
        void start_object(std::string name)
        {
            if (!m_objects.empty() && m_objects.back().empty())
            {
                m_objects.back().rename(std::move(name));
                return;
            }

            m_objects.emplace_back(std::move(name));
        }

        std::vector<math::vec3> m_positions;
        std::vector<math::vec3> m_normals;

        // The current object is the last one. A deque, so it stays valid when more objects are added.
        std::deque<ObjectBuilder> m_objects;

        // From the last usemtl, empty before the first.
        std::string m_material_name;

        std::vector<std::filesystem::path> m_material_libraries;
    };
}

ObjFile::ObjFile(const TextFile& file)
{
    ObjParser parser { file };

    m_objects            = parser.objects();
    m_material_libraries = std::move(parser).material_libraries();
}

const std::vector<ObjFile::object>& ObjFile::objects() const
{
    return m_objects;
}

const std::vector<std::filesystem::path>& ObjFile::material_libraries() const
{
    return m_material_libraries;
}
