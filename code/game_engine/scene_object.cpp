#include "scene_object.hpp"

SceneObject::SceneObject(const Model::object& object)
    : m_object(object)
    , m_position(object.bounds.centre())
{
}

const std::string& SceneObject::name() const
{
    return m_object.name;
}

const std::deque<Model::part>& SceneObject::parts() const
{
    return m_object.parts;
}

const math::aabb& SceneObject::bounds() const
{
    return m_object.bounds;
}

const core::vec3& SceneObject::position() const
{
    return m_position;
}

void SceneObject::set_position(const core::vec3& position)
{
    m_position = position;
}

const math::mat4& SceneObject::rotation() const
{
    return m_rotation;
}

void SceneObject::set_rotation(const math::mat4& rotation)
{
    m_rotation = rotation;
}

math::mat4 SceneObject::transform() const
{
    // Read from the right: move the box's centre to the origin, turn around it, then move it into place.
    return math::mat4::translation(m_position) * m_rotation * math::mat4::translation(m_object.bounds.centre() * -1.0f);
}

math::mat4 SceneObject::inverse_transform() const
{
    // transform() is T(position) R T(-centre), so this takes the steps back in reverse: T(centre) R' T(-position),
    // where R' undoes the rotation. A rotation's inverse is its transpose.
    math::mat4 result;

    for (int column = 0; column < 3; ++column)
    {
        for (int row = 0; row < 3; ++row)
        {
            result[column, row] = m_rotation[row, column];
        }
    }

    // Moving by -position, then turning back, then moving by centre.
    const core::vec3 offset = result.transform_direction(m_position * -1.0f) + m_object.bounds.centre();

    result[3, 0] = offset.x;
    result[3, 1] = offset.y;
    result[3, 2] = offset.z;

    return result;
}

std::optional<float> SceneObject::raycast(const math::ray& ray) const
{
    // The box is in the model's own space, so the ray is moved into that space instead of moving the box into
    // the world. A turned object then has a turned box. The direction keeps the length the transform gives it,
    // so a distance along it is the same distance along the world ray.
    const math::mat4 world_to_model = inverse_transform();

    const math::ray model_ray
    {
        .origin    = world_to_model.transform_point(ray.origin),
        .direction = world_to_model.transform_direction(ray.direction)
    };

    // The box first, which most rays miss, then the triangles inside it, as a box can hold far more than its
    // object, such as a fence's box holding the whole yard.
    if (!m_object.bounds.intersect(model_ray))
    {
        return std::nullopt;
    }

    std::optional<float> nearest;

    for (std::size_t first = 0; first + 2 < m_object.triangles.size(); first += 3)
    {
        const std::optional<float> distance = model_ray.intersect_triangle(m_object.triangles[first], m_object.triangles[first + 1], m_object.triangles[first + 2]);

        if (distance && (!nearest || *distance < *nearest))
        {
            nearest = distance;
        }
    }

    return nearest;
}
