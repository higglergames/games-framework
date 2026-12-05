#pragma once

#include "material.hpp"
#include "text_file.hpp"

// The materials in a Wavefront MTL file, by name. Throws with the file name and line number if the file is
// malformed.
//
// It reads the diffuse color (Kd), specular color (Ks) and shininess (Ns) of each material (newmtl). Ks is read
// the way Blender writes it, where 0.5 means an ordinary non-metal highlight. Anything else, such as textures,
// transparency and the ambient color, is skipped for now.
class MtlFile
{
public:
    explicit MtlFile(const TextFile& file);

    [[nodiscard]] const std::unordered_map<std::string, material>& materials() const;

private:
    std::unordered_map<std::string, material> m_materials;
};
