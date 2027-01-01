#pragma once

#include "material.hpp"
#include "mesh.hpp"

#include "mathematics/aabb.hpp"

// A model loaded from an OBJ file and the MTL files it names, or made in code, uploaded to the GPU. Each object in
// the file keeps its own meshes, one per material, so objects can be placed in the world on their own. Parts whose
// material can't be found use the default material, also when its MTL file is missing or broken, which is warned
// about. Throws if the OBJ file can't be read.
class Model
{
public:
    struct part
    {
        part(const Geometry& geometry, const material& surface);

        Mesh     mesh;
        material surface;
    };

    struct object
    {
        object(std::string name, const math::aabb& bounds, const core::vec3& pivot);

        // Adds a part with the geometry's mesh, and its triangles to the object's.
        void add_part(const Geometry& geometry, const material& surface);

        std::string name;

        // The box around the object's faces, in the model's own space.
        math::aabb bounds;

        // The point a SceneObject turns the object around, in the model's own space: the one the file gives, or
        // else the centre of the box.
        core::vec3 pivot;

        // A deque, because a Mesh can't be moved, which a growing vector would need.
        std::deque<part> parts;

        // Every triangle of the parts, its three corners one after the other, in the model's own space, so a ray
        // can be tested against the shape itself rather than its box. The mesh keeps its own copy for drawing.
        std::vector<core::vec3> triangles;
    };

    // A part of a model made in code: its shape, and the surface it has.
    struct made_part
    {
        Geometry geometry;
        material surface;
    };

    explicit Model(const std::filesystem::path& path);

    // A model of one object made in code, from its parts, such as a character built from spheres. Its box is the
    // one around all their vertices, and it turns around the box's centre.
    Model(std::string object_name, std::span<const made_part> parts);

    // It owns its meshes, which can't be copied.
    Model(const Model&)            = delete;
    Model& operator=(const Model&) = delete;

    // In the order they appear in the file.
    [[nodiscard]] const std::deque<object>& objects() const;

private:
    // A deque, so the objects never move and SceneObjects can keep referring to them.
    std::deque<object> m_objects;
};
