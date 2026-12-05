#pragma once

#include "material.hpp"
#include "mesh.hpp"
#include "opengl_functions.hpp"

// A model loaded from an OBJ file and the MTL files it names, uploaded to the GPU as one mesh per material.
// Parts whose material can't be found use the default material.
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

private:
    // A deque, because a Mesh can't be moved, which a growing vector would need.
    std::deque<part> m_parts;
};
