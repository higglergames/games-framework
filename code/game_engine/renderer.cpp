#include "renderer.hpp"

Renderer::Renderer(const OpenGLFunctions& opengl)
    : m_camera_buffer(opengl, ShaderBindings::CAMERA_BLOCK)
    , m_model_buffer(opengl, ShaderBindings::MODEL_BLOCK)
    , m_light_buffer(opengl, ShaderBindings::LIGHT_BLOCK)
    , m_material_buffer(opengl, ShaderBindings::MATERIAL_BLOCK)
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
    m_material_buffer.set({ .diffuse = material.diffuse, .shininess = material.shininess, .specular = material.specular, .opacity = material.opacity });

    mesh.vertex_array().bind();

    graphics::opengl::Commands::draw_elements(graphics::opengl::command_primitive::triangles, 0, mesh.index_count());
}

void Renderer::draw(const SceneObject& object, const bool see_through) const
{
    const math::mat4 transform = object.transform();
    const model_block placement { .model = transform, .normal_matrix = transform.normal_matrix() };

    for (const Model::part& part : object.parts())
    {
        if (part.surface.is_see_through() == see_through)
        {
            draw(part.mesh, part.surface, placement);
        }
    }
}

void Renderer::draw_solid(const Scene& scene) const
{
    for (const SceneObject& object : scene.objects())
    {
        draw(object, false);
    }
}

void Renderer::draw_see_through(const Scene& scene, const Camera& camera) const
{
    std::vector<const SceneObject*> see_through;

    for (const SceneObject& object : scene.objects())
    {
        if (std::ranges::any_of(object.parts(), [](const Model::part& part) { return part.surface.is_see_through(); }))
        {
            see_through.push_back(&object);
        }
    }

    // By the distance of each object's centre, so the parts of one object keep the model's order.
    const auto distance = [&camera](const SceneObject* object)
    {
        const math::vec3 offset = object->position() - camera.position();

        return math::vec3::dot(offset, offset);
    };

    std::ranges::sort(see_through, std::ranges::greater { }, distance);

    for (const SceneObject* object : see_through)
    {
        draw(*object, true);
    }
}

void Renderer::draw_unlit(const Mesh& mesh, const graphics::opengl::command_primitive primitive, const core::rgb& color, const math::mat4& model) const
{
    m_model_buffer.set({ .model = model });
    m_material_buffer.set({ .diffuse = color, .opacity = 1.0f });

    mesh.vertex_array().bind();

    graphics::opengl::Commands::draw_elements(primitive, 0, mesh.index_count());
}
