#pragma once

#include "collision_box.hpp"
#include "material.hpp"
#include "mathematics/mat4.hpp"
#include "mathematics/ray.hpp"
#include "mesh.hpp"
#include "opengl_functions.hpp"
#include "ray_hit.hpp"

// A model loaded from an OBJ file and the MTL files it names, uploaded to the GPU as one mesh per material.
// Parts whose material can't be found use the default material. Each object in the file has a collision box,
// so rays can find which object they hit.
class Model
{
public:
    struct part
    {
        part(const OpenGLFunctions& opengl, const Geometry& geometry, const material& surface);

        Mesh     mesh;
        material surface;
    };

    Model(const OpenGLFunctions& opengl, const std::filesystem::path& path);

    // It owns its meshes, which can't be copied.
    Model(const Model&)            = delete;
    Model& operator=(const Model&) = delete;

    [[nodiscard]] const std::deque<part>& parts() const;

    [[nodiscard]] const std::vector<collision_box>& collision_boxes() const;

    // The box around all the collision boxes, in the model's own space. Empty at the origin for a model without
    // any.
    [[nodiscard]] math::aabb bounds() const;

    // The nearest collision box the ray hits, with the model placed in the world by transform. The distance is
    // in lengths of the ray's direction, so it is in world units when the direction has length 1.
    [[nodiscard]] std::optional<ray_hit> raycast(const math::ray& ray, const math::mat4& transform) const;

private:
    // A deque, because a Mesh can't be moved, which a growing vector would need.
    std::deque<part> m_parts;

    std::vector<collision_box> m_collision_boxes;
};
