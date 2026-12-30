#include "renderer.hpp"

Renderer::Renderer()
    : m_camera_buffer(ShaderBindings::CAMERA_BLOCK)
    , m_light_buffer(ShaderBindings::LIGHT_BLOCK)
    , m_draw_blocks(ShaderBindings::MODEL_BLOCK, ShaderBindings::MATERIAL_BLOCK)
    , m_instances(ShaderBindings::INSTANCE_STORAGE)
{
    m_no_shadows.create();
    m_no_shadows.allocate(1, 1, graphics::opengl::texture_format::depth32f, graphics::opengl::pixel_format::none, 1);

    m_no_shadows_sampler.create();
    m_no_shadows_sampler.filter(graphics::opengl::sampler_filter::nearest, graphics::opengl::sampler_filter::nearest);
    m_no_shadows_sampler.depth(graphics::opengl::sampler_compare::less_equal);
}

Renderer::~Renderer()
{
    m_no_shadows_sampler.destroy();
    m_no_shadows.destroy();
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
    light_block block = block_of(light);

    block.view_projection      = shadow_map.view_projection();
    block.shadow_normal_offset = shadow_map.texel_size() * 1.5f;
    block.shadow_bias          = shadow_map.depth_bias();
    block.has_shadows          = 1;

    m_light_buffer.set(block);

    shadow_map.bind(ShaderBindings::SHADOW_MAP_UNIT);
}

void Renderer::set_light(const directional_light& light)
{
    m_light_buffer.set(block_of(light));

    m_no_shadows.bind(ShaderBindings::SHADOW_MAP_UNIT);
    m_no_shadows_sampler.bind(ShaderBindings::SHADOW_MAP_UNIT);
}

void Renderer::draw(const Mesh& mesh, const material& material, const math::mat4& model)
{
    draw(mesh, material, { .model = model, .normal_matrix = model.normal_matrix() });
}

void Renderer::draw(const draw_pass pass, const Model& model, const math::mat4& placement, const model_look& look)
{
    for (const auto& object : model.objects())
    {
        draw(pass, object, placement, look);
    }
}

void Renderer::draw(const draw_pass pass, const Model::object& object, const math::mat4& placement, const model_look& look)
{
    draw_parts(pass, object.parts, placement, look);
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

    graphics::opengl::Commands::draw_elements_instanced(graphics::opengl::command_primitive::triangles, 0, mesh.index_count(), static_cast<graphics::opengl::GLuint>(first), static_cast<graphics::opengl::GLint>(instances.size()));
}

void Renderer::draw_solid(const Scene& scene)
{
    for (const auto& object : scene.objects())
    {
        draw_parts(draw_pass::solid, object.parts(), object.transform(), { });
    }
}

void Renderer::draw_see_through(const Scene& scene, const Camera& camera)
{
    std::vector<const SceneObject*> see_through;

    for (const auto& object : scene.objects())
    {
        if (std::ranges::any_of(object.parts(), [](const Model::part& part) { return part.surface.is_see_through(); }))
        {
            see_through.push_back(&object);
        }
    }

    // By the distance of each object's centre, so the parts of one object keep the model's order.
    const auto distance = [&camera](const SceneObject* object)
    {
        const auto offset = object->position() - camera.position();

        return offset.length_squared();
    };

    std::ranges::sort(see_through, std::ranges::greater { }, distance);

    for (const SceneObject* object : see_through)
    {
        draw_parts(draw_pass::see_through, object->parts(), object->transform(), { });
    }
}

void Renderer::draw_unlit(const Mesh& mesh, const graphics::opengl::command_primitive primitive, const core::rgb& color, const math::mat4& model)
{
    m_draw_blocks.set({ .model = model }, { .diffuse = color, .opacity = 1.0f });

    mesh.vertex_array().bind();

    graphics::opengl::Commands::draw_elements(primitive, 0, mesh.index_count());
}

void Renderer::draw(const Mesh& mesh, const material& material, const model_block& placement)
{
    m_draw_blocks.set(placement, block_of(material));

    mesh.vertex_array().bind();

    graphics::opengl::Commands::draw_elements(graphics::opengl::command_primitive::triangles, 0, mesh.index_count());
}

void Renderer::draw_parts(const draw_pass pass, const std::deque<Model::part>& parts, const math::mat4& placement, const model_look& look)
{
    const model_block block { .model = placement, .normal_matrix = placement.normal_matrix() };

    for (const auto& part : parts)
    {
        const material surface = look.applied_to(part.surface);

        // One faded out completely shows nothing.
        if (surface.opacity > 0.0f && surface.is_see_through() == (pass == draw_pass::see_through))
        {
            draw(part.mesh, surface, block);
        }
    }
}

Renderer::light_block Renderer::block_of(const directional_light& light)
{
    return { .direction = light.direction, .intensity = light.intensity, .color = light.color, .ambient = light.ambient };
}

Renderer::material_block Renderer::block_of(const material& material)
{
    return { .diffuse = material.diffuse, .shininess = material.shininess, .specular = material.specular, .opacity = material.opacity };
}
