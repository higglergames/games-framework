#include "renderer.hpp"

Renderer::Renderer(const OpenGLFunctions& opengl)
    : m_opengl(opengl)
    , m_camera_buffer(ShaderBindings::CAMERA_BLOCK)
    , m_light_buffer(ShaderBindings::LIGHT_BLOCK)
    , m_draw_blocks(opengl, ShaderBindings::MODEL_BLOCK, ShaderBindings::MATERIAL_BLOCK)
    , m_instances(opengl, ShaderBindings::INSTANCE_STORAGE)
{
}

void Renderer::begin_frame()
{
    m_draw_blocks.begin_frame();
    m_instances.begin_frame();
}

void Renderer::set_camera(const Camera& camera)
{
    m_camera_buffer.set({ .view = camera.view(), .projection = camera.projection(), .position = camera.position() });
}

void Renderer::set_light(const directional_light& light, const ShadowMap& shadow_map)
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

void Renderer::draw(const Mesh& mesh, const material& material, const math::mat4& model)
{
    draw(mesh, material, { .model = model, .normal_matrix = model.normal_matrix() });
}

void Renderer::draw(const Mesh& mesh, const material& material, const model_block& placement)
{
    m_draw_blocks.set(placement, block_of(material));

    mesh.vertex_array().bind();

    graphics::opengl::Commands::draw_elements(graphics::opengl::command_primitive::triangles, 0, mesh.index_count());
}

void Renderer::draw_instanced(const Mesh& mesh, const material& material, const std::span<const instance> instances)
{
    if (instances.empty())
    {
        return;
    }

    const std::size_t first = m_instances.write(instances);

    // The Model block isn't read: each instance has its own placement.
    m_draw_blocks.set({ .model = math::mat4::identity(), .normal_matrix = math::mat4::identity() }, block_of(material));

    mesh.vertex_array().bind();

    m_opengl.draw_elements_instanced_base_instance(std::to_underlying(graphics::opengl::command_primitive::triangles), mesh.index_count(), graphics::opengl::GL_UNSIGNED_INT, nullptr, static_cast<graphics::opengl::GLsize>(instances.size()), static_cast<graphics::opengl::GLuint>(first));
}

Renderer::material_block Renderer::block_of(const material& material)
{
    return { .diffuse = material.diffuse, .shininess = material.shininess, .specular = material.specular, .opacity = material.opacity };
}

void Renderer::draw(const SceneObject& object, const bool see_through)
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

void Renderer::draw_solid(const Scene& scene)
{
    for (const SceneObject& object : scene.objects())
    {
        draw(object, false);
    }
}

void Renderer::draw_see_through(const Scene& scene, const Camera& camera)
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

void Renderer::draw_unlit(const Mesh& mesh, const graphics::opengl::command_primitive primitive, const core::rgb& color, const math::mat4& model)
{
    m_draw_blocks.set({ .model = model }, { .diffuse = color, .opacity = 1.0f });

    mesh.vertex_array().bind();

    graphics::opengl::Commands::draw_elements(primitive, 0, mesh.index_count());
}
