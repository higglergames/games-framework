#include "obj_file.hpp"

namespace
{
    // Takes the next word from text, skipping spaces, tabs and carriage returns (so files with Windows line
    // endings work), and removes it from text. Returns an empty view when text has no words left.
    std::string_view take_word(std::string_view& text)
    {
        constexpr std::string_view SEPARATORS = " \t\r";

        const std::size_t start = text.find_first_not_of(SEPARATORS);

        if (start == std::string_view::npos)
        {
            text = { };
            return { };
        }

        const std::size_t end = text.find_first_of(SEPARATORS, start);

        const std::string_view word = text.substr(start, end - start);
        text = end == std::string_view::npos ? std::string_view { } : text.substr(end);

        return word;
    }

    // Reads an OBJ file's text into vertices and indices, one line at a time.
    class ObjParser
    {
    public:
        explicit ObjParser(const TextFile& file)
            : m_path(file.path())
        {
            std::string_view content = file.content();

            while (!content.empty())
            {
                const std::size_t line_end = content.find('\n');

                ++m_line_number;
                parse_line(content.substr(0, line_end));

                content = line_end == std::string_view::npos ? std::string_view { } : content.substr(line_end + 1);
            }

            compute_missing_normals();
        }

        [[nodiscard]] Geometry geometry()
        {
            return Geometry { std::move(m_vertices), std::move(m_indices) };
        }

    private:
        void parse_line(std::string_view line)
        {
            // Everything after a # is a comment.
            line = line.substr(0, line.find('#'));

            const std::string_view keyword = take_word(line);

            if (keyword == "v")
            {
                m_positions.push_back(parse_vec3(line));
            }
            else if (keyword == "vn")
            {
                m_normals.push_back(parse_vec3(line));
            }
            else if (keyword == "f")
            {
                parse_face(line);
            }

            // Anything else (vt, o, g, s, usemtl, mtllib, ...) isn't used yet.
        }

        // Reads the first 3 numbers. Positions can have more (w, or a vertex color), which are skipped.
        [[nodiscard]] vec3 parse_vec3(std::string_view text) const
        {
            const float x = parse_float(take_word(text));
            const float y = parse_float(take_word(text));
            const float z = parse_float(take_word(text));

            return { x, y, z };
        }

        void parse_face(std::string_view text)
        {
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
                m_indices.insert(m_indices.end(), { corners[0], corners[corner], corners[corner + 1] });
            }
        }

        // The index of the vertex for a corner such as 3, 3/1, 3//2 or 3/1/2, adding the vertex if this
        // position and normal pair hasn't been seen yet.
        [[nodiscard]] std::uint32_t corner_vertex(const std::string_view corner)
        {
            const std::size_t first_slash  = corner.find('/');
            const std::size_t second_slash = first_slash == std::string_view::npos ? std::string_view::npos : corner.find('/', first_slash + 1);

            const std::size_t position = resolve_index(corner.substr(0, first_slash), m_positions.size(), "position");

            const bool        has_normal = second_slash != std::string_view::npos && second_slash + 1 < corner.size();
            const std::size_t normal     = has_normal ? resolve_index(corner.substr(second_slash + 1), m_normals.size(), "normal") : 0;

            // Normal 0 in the key stands for "no normal", so real normals are stored one higher.
            const std::uint64_t key = (static_cast<std::uint64_t>(position) << 32) | (has_normal ? normal + 1 : 0);

            if (const auto found = m_vertex_lookup.find(key); found != m_vertex_lookup.end())
            {
                return found->second;
            }

            const auto index = static_cast<std::uint32_t>(m_vertices.size());

            m_vertices.push_back({ .position = m_positions[position], .normal = has_normal ? m_normals[normal] : vec3 { } });
            m_needs_normal.push_back(!has_normal);
            m_vertex_lookup.emplace(key, index);

            return index;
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

        [[nodiscard]] float parse_float(const std::string_view text) const
        {
            if (text.empty())
            {
                fail("A number is missing");
            }

            float value { };

            if (const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value); error != std::errc { } || end != text.data() + text.size())
            {
                fail(std::format("'{}' is not a valid number", text));
            }

            return value;
        }

        // Gives each vertex without a normal the average of the normals of the triangles around it, each
        // weighted by the triangle's angle at that vertex. Weighting by angle keeps the result the same however
        // the faces were split into triangles.
        void compute_missing_normals()
        {
            for (std::size_t index = 0; index + 2 < m_indices.size(); index += 3)
            {
                const std::array<std::uint32_t, 3> corners { m_indices[index], m_indices[index + 1], m_indices[index + 2] };

                const vec3& a = m_vertices[corners[0]].position;
                const vec3& b = m_vertices[corners[1]].position;
                const vec3& c = m_vertices[corners[2]].position;

                const vec3 face_normal = vec3::cross(b - a, c - a).normalized();

                for (std::size_t corner = 0; corner < 3; ++corner)
                {
                    const std::uint32_t vertex_index = corners[corner];

                    if (!m_needs_normal[vertex_index])
                    {
                        continue;
                    }

                    const vec3& here     = m_vertices[vertex_index].position;
                    const vec3  to_next  = (m_vertices[corners[(corner + 1) % 3]].position - here).normalized();
                    const vec3  to_other = (m_vertices[corners[(corner + 2) % 3]].position - here).normalized();

                    const float angle = std::acos(std::clamp(vec3::dot(to_next, to_other), -1.0f, 1.0f));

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

        [[noreturn]] void fail(const std::string_view message) const
        {
            throw std::runtime_error(std::format("{} (line {}): {}", m_path.string(), m_line_number, message));
        }

        std::filesystem::path m_path;
        std::size_t           m_line_number { };

        std::vector<vec3> m_positions;
        std::vector<vec3> m_normals;

        std::vector<vertex>        m_vertices;
        std::vector<std::uint32_t> m_indices;
        std::vector<bool>          m_needs_normal;

        // Each position and normal pair already made into a vertex, and that vertex's index.
        std::unordered_map<std::uint64_t, std::uint32_t> m_vertex_lookup;
    };
}

ObjFile::ObjFile(const TextFile& file)
    : m_geometry(ObjParser { file }.geometry())
{
}

const Geometry& ObjFile::geometry() const
{
    return m_geometry;
}
