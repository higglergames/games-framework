#pragma once

#include "material.hpp"
#include "text_file.hpp"

// The materials in a Wavefront MTL file, by name. Throws with the file name and line number if the file is
// malformed.
//
// It reads the diffuse color (Kd), specular color (Ks), shininess (Ns) and opacity (d, or its opposite Tr when
// the material has no d) of each material (newmtl). Ks is read the way Blender writes it, where 0.5 means an
// ordinary non-metal highlight. A material defined twice keeps its first definition, with a warning. Anything
// else, such as textures and the ambient color, is skipped for now.
class MtlFile
{
public:
    explicit MtlFile(const TextFile& file);

    [[nodiscard]] const std::unordered_map<std::string, material>& materials() const;

private:
    std::unordered_map<std::string, material> m_materials;
};
