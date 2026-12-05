#include "renderer.hpp"

#include "commands.hpp"

namespace
{
    // The binding points in the shaders' layout(binding = ...).
    constexpr GLuint CAMERA_BINDING = 0;
    constexpr GLuint  MODEL_BINDING = 1;
}

Renderer::Renderer(const OpenGLFunctions& opengl)
    : m_camera_buffer(opengl, CAMERA_BINDING)
    , m_model_buffer(opengl, MODEL_BINDING)
{
}

void Renderer::set_camera(const Camera& camera) const
{
    m_camera_buffer.set({ .view = camera.view(), .projection = camera.projection() });
}

void Renderer::draw(const Mesh& mesh, const mat4& model) const
{
    m_model_buffer.set({ .model = model });

    mesh.vertex_array().bind();

    Commands::draw_indexed_triangles(mesh.index_count());
}
