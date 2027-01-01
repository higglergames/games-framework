#include "obj_file.hpp"

#include "line_parser.hpp"

#include "core/utf8.hpp"
#include "math/directions.hpp"

namespace
{
    // The smoothing key of a flat face, which shares its normals with no other face: this bit, with the face's
    // number. A smoothing group's key is its number, so the two never meet.
    constexpr auto FLAT_FACE = std::uint64_t { 1 } << 63;

    // A corner as the file gives it: its position's index, its normal's index plus 1, or 0 if it has none, and,
    // when it has none, the smoothing key of its face, which says which faces its normal is averaged over.
    struct corner_key
    {
        bool operator==(const corner_key&) const = default;

        std::size_t   position  { };
        std::size_t   normal    { };
        std::uint64_t smoothing { };
    };

    struct corner_key_hash
    {
        std::size_t operator()(const corner_key& key) const
        {
            auto hash = std::hash<std::size_t> { }(key.position);

            hash ^= std::hash<std::size_t> { }(key.normal) + 0x9E3779B97F4A7C15 + (hash << 6) + (hash >> 2);
            hash ^= std::hash<std::uint64_t> { }(key.smoothing) + 0x9E3779B97F4A7C15 + (hash << 6) + (hash >> 2);

            return hash;
        }
    };

    // The normals of the faces around a corner without one, added up weighted by angle, and the first that has a
    // direction, for when they cancel out, such as on a sheet whose two sides share their corners.
    struct normal_sum
    {
        core::vec3 sum      { };
        core::vec3 fallback { };
    };

    using normal_sums = std::unordered_map<corner_key, normal_sum, corner_key_hash>;

    // The vertices and triangles of one part, built up face by face.
    class PartBuilder
    {
    public:
        explicit PartBuilder(std::string material_name)
            : m_material_name(std::move(material_name))
        {
        }

        // The index of the vertex for this position and normal, adding the vertex if this pair hasn't been
        // seen yet. normal_index is nullopt for corners without a normal, which are told apart by their face's
        // smoothing key too, so faces in other smoothing groups, or flat ones, don't share their normals.
        [[nodiscard]] std::uint32_t vertex_index(const std::size_t position_index, const core::vec3& position, const std::optional<std::size_t> normal_index, const core::vec3& normal, const std::uint64_t smoothing)
        {
            const corner_key key
            {
                .position  = position_index,
                .normal    = normal_index ? *normal_index + 1 : 0,
                .smoothing = normal_index ? 0 : smoothing
            };

            if (const auto found = m_vertex_lookup.find(key); found != m_vertex_lookup.end())
            {
                return found->second;
            }

            const auto index = static_cast<std::uint32_t>(m_vertices.size());

            m_vertices.push_back({ .position = position, .normal = normal_index ? normal : core::vec3 { 0.0f, 0.0f, 0.0f } });
            m_corner_keys.push_back(key);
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
        // the faces were split into triangles. The sums are kept by the position's index in the file and the
        // smoothing key, so the object's parts add to the same sums.
        void add_missing_normals(normal_sums& sums) const
        {
            for (std::size_t index = 0; index + 2 < m_indices.size(); index += 3)
            {
                const std::array corners { m_indices[index], m_indices[index + 1], m_indices[index + 2] };

                const core::vec3& a = m_vertices[corners[0]].position;
                const core::vec3& b = m_vertices[corners[1]].position;
                const core::vec3& c = m_vertices[corners[2]].position;

                const core::vec3 face_normal = cross(b - a, c - a).normalized();

                for (std::size_t corner = 0; corner < 3; ++corner)
                {
                    const std::uint32_t vertex_index = corners[corner];

                    if (!m_needs_normal[vertex_index])
                    {
                        continue;
                    }

                    const core::vec3& here     = m_vertices[vertex_index].position;
                    const core::vec3  to_next  = (m_vertices[corners[(corner + 1) % 3]].position - here).normalized();
                    const core::vec3  to_other = (m_vertices[corners[(corner + 2) % 3]].position - here).normalized();

                    const float angle = std::acos(std::clamp(dot(to_next, to_other), -1.0f, 1.0f));

                    normal_sum& sum = sums[m_corner_keys[vertex_index]];

                    sum.sum += face_normal * angle;

                    if (sum.fallback.length() == 0.0f)
                    {
                        sum.fallback = face_normal;
                    }
                }
            }
        }

        // Gives each vertex without a normal the average of the normals around its position, from the sums
        // add_missing_normals made for every part of the object. Where they cancel out, one face's normal, and
        // where every face has no area, up, so no normal is zero, which would light it black.
        [[nodiscard]] ObjFile::part build(const normal_sums& sums)
        {
            for (std::size_t index = 0; index < m_vertices.size(); ++index)
            {
                if (!m_needs_normal[index])
                {
                    continue;
                }

                const normal_sum& sum = sums.at(m_corner_keys[index]);

                // A sum this short is only rounding left over from normals that cancel out.
                constexpr float SHORTEST_SUM = 1e-4f;

                if (sum.sum.length() > SHORTEST_SUM)
                {
                    m_vertices[index].normal = sum.sum.normalized();
                }
                else if (sum.fallback.length() > 0.0f)
                {
                    m_vertices[index].normal = sum.fallback;
                }
                else
                {
                    m_vertices[index].normal = math::directions::up;
                }
            }

            return { .material_name = std::move(m_material_name), .geometry = Geometry { std::move(m_vertices), std::move(m_indices) } };
        }

    private:
        std::string m_material_name;

        std::vector<vertex>        m_vertices;
        std::vector<std::uint32_t> m_indices;
        std::vector<bool>          m_needs_normal;

        // Each vertex's corner as the file gives it, which the object's parts share.
        std::vector<corner_key> m_corner_keys;

        // Each corner already made into a vertex, and that vertex's index.
        std::unordered_map<corner_key, std::uint32_t, corner_key_hash> m_vertex_lookup;
    };

    // One object's parts, one per material, and the box around its faces.
    class ObjectBuilder
    {
    public:
        explicit ObjectBuilder(std::string name)
            : m_name(std::move(name))
        {
        }

        // Starts over as another object, while this one has no faces. A pivot it was given belonged to the old one.
        void restart(std::string name)
        {
            m_name = std::move(name);
            m_pivot.reset();
        }

        void set_pivot(const core::vec3& pivot)
        {
            m_pivot = pivot;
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
        void include(const core::vec3& point)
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
            ObjFile::object object { .name = std::move(m_name), .bounds = m_bounds, .pivot = m_pivot.value_or(m_bounds.centre()) };

            // Normals that the file doesn't give are averaged over the whole object, so a smooth surface stays
            // smooth where it changes material.
            normal_sums sums;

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

        // From the file's pivot, nothing if it has none for this object.
        std::optional<core::vec3> m_pivot;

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
                read_material_libraries(line);
            }
            else if (keyword == "o")
            {
                start_object(std::string { trim(line) });
            }
            else if (keyword == "pivot")
            {
                read_pivot(line);
            }
            else if (keyword == "s")
            {
                read_smoothing_group(take_word(line));
            }

            // Anything else (vt, g, ...) isn't used yet.
        }

        // The format separates the file names with spaces, so a name can't hold one, but Blender writes a name
        // that has spaces as it is, such as "My House.mtl". So the rest of the line is one name when a file of that
        // name is there, and else a name for each word.
        void read_material_libraries(std::string_view line)
        {
            const auto folder = path().parent_path();
            const auto whole  = folder / core::utf8::to_path(trim(line));

            if (std::error_code error; is_regular_file(whole, error))
            {
                m_material_libraries.push_back(whole);
                return;
            }

            for (auto name = take_word(line); !name.empty(); name = take_word(line))
            {
                m_material_libraries.push_back(folder / core::utf8::to_path(name));
            }
        }

        // The point the current object turns around. Like a face, one before the first o goes to an object with an
        // empty name.
        void read_pivot(std::string_view line)
        {
            if (m_objects.empty())
            {
                start_object({ });
            }

            m_objects.back().set_pivot(take_vec3(line));
        }

        // s off and s 0 make the faces after it flat, and s and a number puts them in that smoothing group.
        void read_smoothing_group(const std::string_view value)
        {
            if (value == "off")
            {
                m_smoothing_group.reset();
                return;
            }

            if (const auto group = parse_integer<std::uint32_t>(value); group == 0)
            {
                m_smoothing_group.reset();
            }
            else
            {
                m_smoothing_group = group;
            }
        }

        void parse_face(std::string_view text)
        {
            // Faces before the first o go into an object with an empty name.
            if (m_objects.empty())
            {
                start_object({ });
            }

            auto& object = m_objects.back();
            auto& part   = object.part_for(m_material_name);

            // A flat face has a key of its own, so its corners share no normal with another face.
            const auto smoothing = m_smoothing_group ? *m_smoothing_group : FLAT_FACE | m_face_count;

            ++m_face_count;

            std::vector<std::uint32_t> corners;

            for (auto corner = take_word(text); !corner.empty(); corner = take_word(text))
            {
                corners.push_back(corner_vertex(corner, object, part, smoothing));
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
        [[nodiscard]] std::uint32_t corner_vertex(const std::string_view corner, ObjectBuilder& object, PartBuilder& part, const std::uint64_t smoothing)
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

            return part.vertex_index(position, m_positions[position], normal, normal ? m_normals[*normal] : core::vec3 { 0.0f, 0.0f, 0.0f }, smoothing);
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
                m_objects.back().restart(std::move(name));
                return;
            }

            m_objects.emplace_back(std::move(name));
        }

        std::vector<core::vec3> m_positions;
        std::vector<core::vec3> m_normals;

        // The current object is the last one. A deque, so it stays valid when more objects are added.
        std::deque<ObjectBuilder> m_objects;

        // From the last usemtl, empty before the first.
        std::string m_material_name;

        // From the last s: nothing for flat faces. Before the first s, 0, so a file without any smooths every
        // face with its neighbours, as one without normals was always shown.
        std::optional<std::uint64_t> m_smoothing_group { 0 };

        // Faces read so far, which numbers the flat ones' smoothing keys.
        std::uint64_t m_face_count { };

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
