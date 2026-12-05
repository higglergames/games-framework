#pragma once

#include "camera.hpp"
#include "mat4.hpp"
#include "mesh.hpp"
#include "opengl_functions.hpp"
#include "uniform_buffer.hpp"

// Draws meshes. The camera and model matrices reach the shaders through uniform buffers, at the bindings
// the shaders declare: the Camera block at 0 and the Model block at 1.
class Renderer
{
public:
    explicit Renderer(const OpenGLFunctions& opengl);

    // It owns its uniform buffers, which can't be copied.
    Renderer(const Renderer&)            = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Uploads the camera's matrices, used by every draw until the camera is set again.
    void set_camera(const Camera& camera) const;

    // Draws the mesh with the bound shader program, placed in the world by model.
    void draw(const Mesh& mesh, const mat4& model) const;

private:
    // These match the std140 uniform blocks in the shaders.
    struct camera_block
    {
        mat4 view;
        mat4 projection;
    };

    struct model_block
    {
        mat4 model;
    };

    static_assert(sizeof(camera_block) == 2 * 16 * sizeof(float));
    static_assert(sizeof(model_block)  ==     16 * sizeof(float));

    UniformBuffer<camera_block> m_camera_buffer;
    UniformBuffer<model_block>  m_model_buffer;
};
