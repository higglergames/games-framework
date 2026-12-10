#include "renderer.hpp"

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
    draw(mesh, material, { .model = model, .normal_matrix = model.normal_matrix() });
}

void Renderer::draw(const Mesh& mesh, const material& material, const model_block& placement) const
{
    m_model_buffer.set(placement);
    m_material_buffer.set({ .diffuse = material.diffuse, .shininess = material.shininess, .specular = material.specular });

    mesh.vertex_array().bind();

    Commands::draw_indexed(Primitive::Triangles, mesh.index_count());
}

void Renderer::draw(const SceneObject& object) const
{
    const math::mat4 transform = object.transform();
    const model_block placement { .model = transform, .normal_matrix = transform.normal_matrix() };

    for (const Model::part& part : object.parts())
    {
        draw(part.mesh, part.surface, placement);
    }
}

void Renderer::draw(const Scene& scene) const
{
    for (const SceneObject& object : scene.objects())
    {
        draw(object);
    }
}

void Renderer::draw_unlit(const Mesh& mesh, const Primitive primitive, const core::rgb& color, const math::mat4& model) const
{
    m_model_buffer.set({ .model = model });
    m_material_buffer.set({ .diffuse = color });

    mesh.vertex_array().bind();

    Commands::draw_indexed(primitive, mesh.index_count());
}
