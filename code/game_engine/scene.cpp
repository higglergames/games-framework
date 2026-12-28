#include "scene.hpp"

void Scene::add(const Model& model)
{
    for (const Model::object& object : model.objects())
    {
        m_objects.emplace_back(object);
    }
}

std::deque<SceneObject>& Scene::objects()
{
    return m_objects;
}

const std::deque<SceneObject>& Scene::objects() const
{
    return m_objects;
}

std::optional<ray_hit> Scene::raycast(const math::ray& ray)
{
    std::optional<ray_hit> nearest;

    for (SceneObject& object : m_objects)
    {
        const std::optional<float> distance = object.raycast(ray);

        if (distance && (!nearest || *distance < nearest->distance))
        {
            nearest = ray_hit { .object = &object, .distance = *distance };
        }
    }

    return nearest;
}

math::aabb Scene::bounds() const
{
    if (m_objects.empty())
    {
        return { .minimum = { }, .maximum = { } };
    }

    // The first object's box is the start, which the others then widen.
    math::aabb result = m_objects.front().bounds().transformed(m_objects.front().transform());

    for (const SceneObject& object : m_objects | std::views::drop(1))
    {
        const math::aabb placed = object.bounds().transformed(object.transform());

        result.include(placed.minimum);
        result.include(placed.maximum);
    }

    return result;
}
