#pragma once

#include "model.hpp"
#include "core/vec3.hpp"
#include "mathematics/mat4.hpp"
#include "mathematics/ray.hpp"

// One object of a model, placed in the world. It turns around its pivot, which is the centre of its box unless the
// model file gives another point, such as a door's hinge. Its position is where the pivot is in the world, so it
// starts where the model file put it.
class SceneObject
{
public:
    // Refers to the model's object, so the model must outlive it.
    explicit SceneObject(const Model::object& object);

    [[nodiscard]] const std::string&             name() const;
    [[nodiscard]] const std::deque<Model::part>& parts() const;

    // The box around the object, in the model's own space.
    [[nodiscard]] const math::aabb& bounds() const;

    // Where its pivot is in the world.
    [[nodiscard]] const core::vec3& position() const;
    void set_position(const core::vec3& position);

    // How it is turned around its pivot, as a rotation matrix. It must be a pure rotation, with no
    // scaling or move, since inverse_transform() undoes it by transposing it.
    [[nodiscard]] const math::mat4& rotation() const;
    void set_rotation(const math::mat4& rotation);

    // Places the model's object in the world: turns it around its pivot, then moves the pivot to position.
    [[nodiscard]] math::mat4 transform() const;

    // The matrix that undoes transform(), taking world points into the model's own space. It is built from the
    // position and rotation directly, which is much cheaper than a general inverse.
    [[nodiscard]] math::mat4 inverse_transform() const;

    // How far along the ray it first touches one of the object's triangles, from either side, in lengths of the
    // ray's direction. Nothing if it misses them, even inside the object's box.
    [[nodiscard]] std::optional<float> raycast(const math::ray& ray) const;

private:
    const Model::object& m_object;

    core::vec3 m_position { };
    math::mat4 m_rotation;
};
