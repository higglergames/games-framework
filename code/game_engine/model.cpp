#include "model.hpp"

#include "files/mtl_file.hpp"
#include "files/obj_file.hpp"
#include "files/text_file.hpp"

#include "core/logger.hpp"
#include "core/utf8.hpp"

Model::part::part(const Geometry& geometry, const material& surface)
    : mesh(geometry)
    , surface(surface)
{
}

Model::object::object(std::string name, const math::aabb& bounds, const core::vec3& pivot)
    : name(std::move(name))
    , bounds(bounds)
    , pivot(pivot)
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

    // A material library that is missing or broken only loses its materials, with a warning: the model still
    // loads, and the parts that use them get the default material.
    for (const std::filesystem::path& library : obj.material_libraries())
    {
        try
        {
            const MtlFile mtl { TextFile { library } };

            materials.insert(mtl.materials().begin(), mtl.materials().end());
        }
        catch (const std::runtime_error& error)
        {
            core::Logger::error("{}: its parts use the default material instead of those in {}: {}", core::utf8::to_string(path), core::utf8::to_string(library.filename()), error.what());
        }
    }

    for (const ObjFile::object& obj_object : obj.objects())
    {
        object& model_object = m_objects.emplace_back(obj_object.name, obj_object.bounds, obj_object.pivot);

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

    const math::aabb box = bounds.value_or(math::aabb { .minimum = { }, .maximum = { } });

    object& model_object = m_objects.emplace_back(std::move(object_name), box, box.centre());

    for (const made_part& made : parts)
    {
        model_object.add_part(made.geometry, made.surface);
    }
}

const std::deque<Model::object>& Model::objects() const
{
    return m_objects;
}
