#include "model.hpp"

#include "mtl_file.hpp"
#include "obj_file.hpp"
#include "text_file.hpp"

Model::part::part(const OpenGLFunctions& opengl, const Geometry& geometry, const material& surface)
    : mesh(opengl, geometry)
    , surface(surface)
{
}

Model::Model(const OpenGLFunctions& opengl, const std::filesystem::path& path)
{
    const ObjFile obj { TextFile { path } };

    std::unordered_map<std::string, material> materials;

    for (const std::filesystem::path& library : obj.material_libraries())
    {
        const MtlFile mtl { TextFile { library } };

        materials.insert(mtl.materials().begin(), mtl.materials().end());
    }

    for (const ObjFile::part& obj_part : obj.parts())
    {
        const auto found = materials.find(obj_part.material_name);

        m_parts.emplace_back(opengl, obj_part.geometry, found != materials.end() ? found->second : material { });
    }
}

const std::deque<Model::part>& Model::parts() const
{
    return m_parts;
}
