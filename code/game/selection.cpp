#include "selection.hpp"

#include "opengl/shader_source.hpp"

#include "core/logger.hpp"
#include "graphics/opengl/commands.hpp"
#include "math/colors.hpp"

Selection::Selection(const std::filesystem::path& shaders_directory)
    : m_outline_pipeline({ .depth_test = false, .cull_back_faces = false, .srgb_framebuffer = true })
    , m_gizmo_pipeline({ .depth_test = true, .cull_back_faces = false, .srgb_framebuffer = true })
    , m_box_edges(Geometry::box_edges())
    , m_gizmo(Gizmo::settings { })
{
    m_unlit_program.create();

    graphics::opengl::ShaderStage<graphics::opengl::shader_stage_type::vertex>   vertex_shader;
    graphics::opengl::ShaderStage<graphics::opengl::shader_stage_type::fragment> fragment_shader;

    vertex_shader.create();
    fragment_shader.create();

    try
    {
        vertex_shader.compile(ShaderSource { TextFile { shaders_directory / "unlit.vert" } }.text());
        fragment_shader.compile(ShaderSource { TextFile { shaders_directory / "unlit.frag" } }.text());
        m_unlit_program.link(vertex_shader, fragment_shader);
    }
    catch (...)
    {
        fragment_shader.destroy();
        vertex_shader.destroy();
        m_unlit_program.destroy();
        throw;
    }

    fragment_shader.destroy();
    vertex_shader.destroy();
}

Selection::~Selection()
{
    m_unlit_program.destroy();
}

void Selection::set_viewport_height(const int height)
{
    m_gizmo.set_viewport_height(height);
}

bool Selection::dragging() const
{
    return m_selected != nullptr && m_gizmo.dragging();
}

bool Selection::holds(const SceneObject& object) const
{
    return m_selected == &object && m_gizmo.dragging();
}

void Selection::update(const platform::WindowInput& input, const std::optional<math::ray>& mouse_ray, const Camera& camera, Scene& scene, const bool interface_has_mouse, const bool interface_has_keyboard, const bool clicks, const use_function& use)
{
    // The mode keys work wherever the mouse is, and with nothing selected, as the status line shows the mode. Not
    // while typing in a text field, nor with the menu open.
    if (!interface_has_keyboard)
    {
        if (input.is_key_down(platform::Key::W))
        {
            m_gizmo.set_mode(gizmo_mode::translate);
        }
        else if (input.is_key_down(platform::Key::E))
        {
            m_gizmo.set_mode(gizmo_mode::rotate);
        }
    }

    // Typing in a text field leaves the gizmo alone too.
    const bool gizmo_updated   = m_selected != nullptr && (dragging() || (!interface_has_mouse && !interface_has_keyboard));
    const bool gizmo_has_mouse = gizmo_updated && m_gizmo.update(input, mouse_ray, camera, *m_selected);

    if (!gizmo_updated)
    {
        m_gizmo.forget_hover();
    }

    m_hovered.reset();

    if (mouse_ray && !gizmo_has_mouse)
    {
        m_hovered = scene.raycast(*mouse_ray);
    }

    if (clicks && !gizmo_has_mouse && !interface_has_mouse && input.was_mouse_button_pressed(platform::MouseButton::Left))
    {
        if (m_hovered && use(*m_hovered->object))
        {
            core::Logger::info("Used {}", m_hovered->object->name());
            return;
        }

        m_selected = m_hovered ? m_hovered->object : nullptr;

        if (m_selected != nullptr)
        {
            core::Logger::info("Selected {} at a distance of {:.2f}", m_selected->name(), m_hovered->distance);
        }
        else
        {
            core::Logger::info("Selected nothing");
        }
    }
}

std::string Selection::status() const
{
    return std::format("Gizmo: {}\nSelected: {}\nHovered: {}",
        m_gizmo.mode() == gizmo_mode::translate ? "move (W)" : "rotate (E)",
        m_selected != nullptr ? m_selected->name() : "nothing",
        m_hovered ? m_hovered->object->name() : "nothing");
}

std::optional<Gizmo::drag_amount> Selection::dragged(const Camera& camera) const
{
    if (m_selected == nullptr)
    {
        return std::nullopt;
    }

    return m_gizmo.dragged(camera, *m_selected);
}

void Selection::draw(Renderer& renderer, const Camera& camera) const
{
    m_outline_pipeline.apply();
    m_unlit_program.bind();

    if (m_selected != nullptr)
    {
        draw_box(renderer, *m_selected, math::colors::white);
    }

    if (m_hovered && m_hovered->object != m_selected)
    {
        draw_box(renderer, *m_hovered->object, math::colors::highlight);
    }

    if (m_selected != nullptr)
    {
        m_gizmo_pipeline.apply();
        graphics::opengl::Commands::clear(graphics::opengl::command_clear_buffer::depth);

        m_gizmo.draw(renderer, camera, *m_selected);
    }
}

void Selection::draw_box(Renderer& renderer, const SceneObject& object, const core::rgb& color) const
{
    // The edges are stretched to the box's size and moved to its smallest corner, in the model's space.
    const math::aabb& bounds = object.bounds();

    renderer.draw_unlit(m_box_edges, graphics::opengl::command_primitive::lines, color, object.transform() * math::mat4::translation(bounds.minimum) * math::mat4::scaling(bounds.size()));
}
