#include "mtl_file.hpp"

#include "line_parser.hpp"
#include "core/rgb.hpp"

// The lowest shininess used, since Blender writes 0 for its roughest surfaces.
constexpr float MINIMUM_SHININESS = 1.0f;

// Blender writes its Specular setting as Ks, where the default 0.5 stands for the 4% of light that most
// non-metal surfaces reflect head on. This turns it into that reflected amount.
constexpr float BLENDER_SPECULAR_SCALE = 0.08f;

namespace
{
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
                const core::rgb specular = take_color(line);

                current().specular = { specular.r * BLENDER_SPECULAR_SCALE, specular.g * BLENDER_SPECULAR_SCALE, specular.b * BLENDER_SPECULAR_SCALE };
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

        [[nodiscard]] core::rgb take_color(std::string_view& text) const
        {
            const math::vec3 values = take_vec3(text);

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
