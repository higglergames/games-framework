#include "scene.hpp"

void Scene::add(const Model& model)
{
    for (const auto& object : model.objects())
    {
        _objects.emplace_back(object);
    }
}

std::deque<SceneObject>& Scene::objects()
{
    return _objects;
}

const std::deque<SceneObject>& Scene::objects() const
{
    return _objects;
}

std::optional<ray_hit> Scene::raycast(const math::ray& ray)
{
    std::optional<ray_hit> nearest;

    for (auto& object : _objects)
    {
        const auto distance = object.raycast(ray);

        if (distance && (!nearest || *distance < nearest->distance))
        {
            nearest = ray_hit { .object = &object, .distance = *distance };
        }
    }

    return nearest;
}

math::aabb Scene::bounds() const
{
    if (_objects.empty())
    {
        return { .minimum = { }, .maximum = { } };
    }

    // The first object's box is the start, which the others then widen.
    auto result = _objects.front().bounds().transformed(_objects.front().transform());

    for (const auto& object : _objects | std::views::drop(1))
    {
        const auto placed = object.bounds().transformed(object.transform());

        result.include(placed.minimum);
        result.include(placed.maximum);
    }

    return result;
}
