#pragma once

#include "mathematics/aabb.hpp"
#include "mathematics/ray.hpp"
#include "model.hpp"
#include "ray_hit.hpp"
#include "scene_object.hpp"

// The objects placed in the world.
class Scene
{
public:
    // Places each of the model's objects where the model file put it. The model must outlive the scene.
    void add(const Model& model);

    // A deque, so adding objects never moves the ones already there and pointers to them stay valid.
    [[nodiscard]] std::deque<SceneObject>&       objects();
    [[nodiscard]] const std::deque<SceneObject>& objects() const;

    // The nearest object whose triangles the ray hits. The distance is in lengths of the ray's direction, so it is in
    // world units when the direction has length 1.
    [[nodiscard]] std::optional<ray_hit> raycast(const math::ray& ray);

    // The box around every object as placed in the world. Empty at the origin for a scene without any.
    [[nodiscard]] math::aabb bounds() const;

private:
    std::deque<SceneObject> m_objects;
};
