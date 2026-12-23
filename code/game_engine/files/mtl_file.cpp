#include "mtl_file.hpp"

#include "line_parser.hpp"
#include "math/rgb.hpp"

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

                // The first is kept, and the second's properties go into one that is thrown away, so the rest
                // of the file is still read.
                if (added)
                {
                    m_current = &found->second;
                }
                else
                {
                    warn(std::format("The material '{}' is defined twice, so the first is used", found->first));

                    m_ignored = { };
                    m_current = &m_ignored;
                }

                m_current_has_dissolve = false;
            }
            else if (keyword == "Kd")
            {
                current().diffuse = take_color(line);
            }
            else if (keyword == "Ks")
            {
                const math::rgb specular = take_color(line);

                current().specular = { specular.r * BLENDER_SPECULAR_SCALE, specular.g * BLENDER_SPECULAR_SCALE, specular.b * BLENDER_SPECULAR_SCALE };
            }
            else if (keyword == "Ns")
            {
                current().shininess = std::max(parse_float(take_word(line)), MINIMUM_SHININESS);
            }
            else if (keyword == "d")
            {
                current().opacity      = take_fraction(line);
                m_current_has_dissolve = true;
            }
            else if (keyword == "Tr")
            {
                // Transparency, which some exporters write instead of d: how much shows through. Others write
                // both, some with Tr meaning the same as d, so a material's d wins, before or after its Tr.
                const float transparency = take_fraction(line);

                if (!m_current_has_dissolve)
                {
                    current().opacity = 1.0f - transparency;
                }
            }

            // Anything else (Ka, Ke, Ni, illum, map_Kd, ...) isn't used yet.
        }

        [[nodiscard]] material& current() const
        {
            if (m_current == nullptr)
            {
                fail("A material property comes before any newmtl");
            }

            return *m_current;
        }

        // A number from 0 to 1, as d and Tr hold.
        [[nodiscard]] float take_fraction(std::string_view& text) const
        {
            const float value = parse_float(take_word(text));

            if (value < 0.0f || value > 1.0f)
            {
                fail(std::format("The value {} isn't from 0 to 1", value));
            }

            return value;
        }

        // Red, green and blue, as Kd and Ks hold. The MTL format lets green and blue be left out, for a grey
        // whose three are the red.
        [[nodiscard]] math::rgb take_color(std::string_view& text) const
        {
            const float red = parse_float(take_word(text));

            if (trim(text).empty())
            {
                return { red, red, red };
            }

            const float green = parse_float(take_word(text));
            const float blue  = parse_float(take_word(text));

            return { red, green, blue };
        }

        // Pointers into an unordered_map stay valid when more materials are added.
        std::unordered_map<std::string, material> m_materials;
        material*                                 m_current { };

        // Where the properties of a material defined a second time go.
        material m_ignored;

        // Whether the current material has a d, which then wins over its Tr.
        bool m_current_has_dissolve { };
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
