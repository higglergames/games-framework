#pragma once

#include "mathematics/mat4.hpp"
#include "mathematics/ray.hpp"
#include "mathematics/vec3.hpp"
#include "model.hpp"

// One object of a model, placed in the world. It turns around the centre of its box, and its position is where
// that centre is in the world, so it starts where the model file put it.
class SceneObject
{
public:
    // Refers to the model's object, so the model must outlive it.
    explicit SceneObject(const Model::object& object);

    [[nodiscard]] const std::string&             name() const;
    [[nodiscard]] const std::deque<Model::part>& parts() const;

    // The box around the object, in the model's own space.
    [[nodiscard]] const math::aabb& bounds() const;

    // Where the centre of its box is in the world.
    [[nodiscard]] const math::vec3& position() const;
    void set_position(const math::vec3& position);

    // How it is turned around the centre of its box, as a rotation matrix.
    [[nodiscard]] const math::mat4& rotation() const;
    void set_rotation(const math::mat4& rotation);

    // Places the model's object in the world: turns it around the centre of its box, then moves that centre to
    // position.
    [[nodiscard]] math::mat4 transform() const;

    // How far along the ray it first touches the object's box, in lengths of the ray's direction. Nothing if it
    // misses.
    [[nodiscard]] std::optional<float> raycast(const math::ray& ray) const;

private:
    const Model::object& m_object;

    math::vec3 m_position;
    math::mat4 m_rotation;
};
