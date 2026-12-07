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

    m_collision_boxes = obj.collision_boxes();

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

const std::vector<collision_box>& Model::collision_boxes() const
{
    return m_collision_boxes;
}

// TODO maybe to move this into a physics class? it seems more appropriate than here
math::aabb Model::bounds() const
{
    if (m_collision_boxes.empty())
    {
        return { };
    }

    math::aabb result = m_collision_boxes.front().bounds;

    for (const collision_box& box : m_collision_boxes)
    {
        result.include(box.bounds.minimum);
        result.include(box.bounds.maximum);
    }

    return result;
}

std::optional<ray_hit> Model::raycast(const math::ray& ray, const math::mat4& transform) const
{
    // The boxes are in the model's own space, so the ray is moved into that space instead of moving every box
    // into the world. A rotated model then has rotated boxes. The direction keeps the length the transform
    // gives it, so a distance along it is the same distance along the world ray.
    const math::mat4 world_to_model = transform.inverse();

    const math::ray model_ray
    {
        .origin    = world_to_model.transform_point(ray.origin),
        .direction = world_to_model.transform_direction(ray.direction)
    };

    std::optional<ray_hit> nearest;

    for (const collision_box& box : m_collision_boxes)
    {
        const std::optional<float> distance = box.bounds.intersect(model_ray);

        if (distance && (!nearest || *distance < nearest->distance))
        {
            nearest = ray_hit { .box = &box, .distance = *distance };
        }
    }

    return nearest;
}
