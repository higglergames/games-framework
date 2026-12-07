#pragma once

#include "material.hpp"
#include "mathematics/aabb.hpp"
#include "mesh.hpp"
#include "opengl_functions.hpp"

// A model loaded from an OBJ file and the MTL files it names, uploaded to the GPU. Each object in the file keeps
// its own meshes, one per material, so objects can be placed in the world on their own. Parts whose material
// can't be found use the default material.
class Model
{
public:
    struct part
    {
        part(const OpenGLFunctions& opengl, const Geometry& geometry, const material& surface);

        Mesh     mesh;
        material surface;
    };

    struct object
    {
        object(std::string name, const math::aabb& bounds);

        std::string name;

        // The box around the object's faces, in the model's own space.
        math::aabb bounds;

        // A deque, because a Mesh can't be moved, which a growing vector would need.
        std::deque<part> parts;
    };

    Model(const OpenGLFunctions& opengl, const std::filesystem::path& path);

    // It owns its meshes, which can't be copied.
    Model(const Model&)            = delete;
    Model& operator=(const Model&) = delete;

    // In the order they appear in the file.
    [[nodiscard]] const std::deque<object>& objects() const;

private:
    // A deque, so the objects never move and SceneObjects can keep referring to them.
    std::deque<object> m_objects;
};
