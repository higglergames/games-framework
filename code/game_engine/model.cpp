#include "model.hpp"

#include "mtl_file.hpp"
#include "obj_file.hpp"
#include "text_file.hpp"

Model::part::part(const Geometry& geometry, const material& surface)
    : mesh(geometry)
    , surface(surface)
{
}

Model::object::object(std::string name, const math::aabb& bounds)
    : name(std::move(name))
    , bounds(bounds)
{
}

void Model::object::add_part(const Geometry& geometry, const material& surface)
{
    parts.emplace_back(geometry, surface);

    const std::vector<vertex>&        vertices = geometry.vertices();
    const std::vector<std::uint32_t>& indices  = geometry.indices();

    triangles.reserve(triangles.size() + indices.size() / 3 * 3);

    for (std::size_t first = 0; first + 2 < indices.size(); first += 3)
    {
        for (std::size_t corner = first; corner < first + 3; ++corner)
        {
            triangles.push_back(vertices.at(indices[corner]).position);
        }
    }
}

Model::Model(const std::filesystem::path& path)
{
    const ObjFile obj { TextFile { path } };

    std::unordered_map<std::string, material> materials;

    for (const std::filesystem::path& library : obj.material_libraries())
    {
        const MtlFile mtl { TextFile { library } };

        materials.insert(mtl.materials().begin(), mtl.materials().end());
    }

    for (const ObjFile::object& obj_object : obj.objects())
    {
        object& model_object = m_objects.emplace_back(obj_object.name, obj_object.bounds);

        for (const ObjFile::part& obj_part : obj_object.parts)
        {
            const auto found = materials.find(obj_part.material_name);

            model_object.add_part(obj_part.geometry, found != materials.end() ? found->second : material { });
        }
    }
}

Model::Model(std::string object_name, const std::span<const made_part> parts)
{
    std::optional<math::aabb> bounds;

    for (const made_part& made : parts)
    {
        for (const vertex& corner : made.geometry.vertices())
        {
            if (!bounds)
            {
                bounds = math::aabb { corner.position, corner.position };
            }

            bounds->include(corner.position);
        }
    }

    object& model_object = m_objects.emplace_back(std::move(object_name), bounds.value_or(math::aabb { .minimum = { }, .maximum = { } }));

    for (const made_part& made : parts)
    {
        model_object.add_part(made.geometry, made.surface);
    }
}

const std::deque<Model::object>& Model::objects() const
{
    return m_objects;
}
