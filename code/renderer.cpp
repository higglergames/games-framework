#include "renderer.hpp"

#include "commands.hpp"

// The binding points in the shaders' layout(binding = ...).
constexpr GLuint   CAMERA_BINDING = 0;
constexpr GLuint    MODEL_BINDING = 1;
constexpr GLuint    LIGHT_BINDING = 2;
constexpr GLuint MATERIAL_BINDING = 3;

Renderer::Renderer(const OpenGLFunctions& opengl)
    : m_camera_buffer(opengl, CAMERA_BINDING)
    , m_model_buffer(opengl, MODEL_BINDING)
    , m_light_buffer(opengl, LIGHT_BINDING)
    , m_material_buffer(opengl, MATERIAL_BINDING)
{
}

void Renderer::set_camera(const Camera& camera) const
{
    m_camera_buffer.set({ .view = camera.view(), .projection = camera.projection(), .position = camera.position() });
}

void Renderer::set_light(const directional_light& light, const ShadowMap& shadow_map) const
{
    m_light_buffer.set(
    {
        .view_projection      = shadow_map.view_projection(),
        .direction            = light.direction,
        .intensity            = light.intensity,
        .color                = light.color,
        .ambient              = light.ambient,
        .shadow_normal_offset = shadow_map.texel_size() * 1.5f,
        .shadow_bias          = shadow_map.depth_bias()
    });
}

void Renderer::draw(const Mesh& mesh, const material& material, const math::mat4& model) const
{
    m_model_buffer.set({ .model = model });
    m_material_buffer.set({ .diffuse = material.diffuse, .shininess = material.shininess, .specular = material.specular });

    mesh.vertex_array().bind();

    Commands::draw_indexed(Primitive::Triangles, mesh.index_count());
}

void Renderer::draw(const Model& model, const math::mat4& transform) const
{
    for (const Model::part& part : model.parts())
    {
        draw(part.mesh, part.surface, transform);
    }
}

void Renderer::draw_lines(const Mesh& mesh, const core::rgb& color, const math::mat4& model) const
{
    m_model_buffer.set({ .model = model });
    m_material_buffer.set({ .diffuse = color });

    mesh.vertex_array().bind();

    Commands::draw_indexed(Primitive::Lines, mesh.index_count());
}
