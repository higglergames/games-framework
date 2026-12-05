#include "mtl_file.hpp"

#include "line_parser.hpp"

namespace
{
    // The lowest shininess used. With 0 the highlight would cover the whole lit side at full strength.
    constexpr float MINIMUM_SHININESS = 1.0f;

    // Reads an MTL file's text into materials.
    class MtlParser final : public LineParser
    {
    public:
        explicit MtlParser(const TextFile& file)
            : LineParser(file.path())
        {
            parse(file.content());
        }

        [[nodiscard]] std::unordered_map<std::string, material> materials()
        {
            return std::move(m_materials);
        }

    private:
        void parse_line(std::string_view line) override
        {
            const std::string_view keyword = take_word(line);

            if (keyword == "newmtl")
            {
                const auto [found, added] = m_materials.try_emplace(std::string { trim(line) });

                if (!added)
                {
                    fail(std::format("The material '{}' is defined twice", found->first));
                }

                m_current = &found->second;
            }
            else if (keyword == "Kd")
            {
                current().diffuse = take_color(line);
            }
            else if (keyword == "Ks")
            {
                current().specular = take_color(line);
            }
            else if (keyword == "Ns")
            {
                current().shininess = std::max(parse_float(take_word(line)), MINIMUM_SHININESS);
            }

            // Anything else (Ka, Ke, Ni, d, illum, map_Kd, ...) isn't used yet.
        }

        [[nodiscard]] material& current() const
        {
            if (m_current == nullptr)
            {
                fail("A material property comes before any newmtl");
            }

            return *m_current;
        }

        [[nodiscard]] color_rgb take_color(std::string_view& text) const
        {
            const vec3 values = take_vec3(text);

            return { values.x, values.y, values.z };
        }

        // Pointers into an unordered_map stay valid when more materials are added.
        std::unordered_map<std::string, material> m_materials;
        material*                                 m_current { };
    };
}

MtlFile::MtlFile(const TextFile& file)
    : m_materials(MtlParser { file }.materials())
{
}

const std::unordered_map<std::string, material>& MtlFile::materials() const
{
    return m_materials;
}
