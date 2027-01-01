#include "demo.hpp"

#include "opengl/shader_source.hpp"

#include "core/logger.hpp"
#include "core/utf8.hpp"

Demo::Demo(Application& application, const bool showcase)
    : m_application(application)
    , m_yard(application.opengl(), application.app_directory() / "shaders", application.app_directory() / "models")
    , m_selection(application.app_directory() / "shaders")
    , m_overlay_pipeline(PipelineState::overlay_settings())
    , m_font(application.app_directory(), application.user_directory() / "cache", application.interface_scale())
    , m_sprite_atlas(application.app_directory() / "sprites", application.user_directory() / "cache" / "sprites.png", { })
    , m_click_sound(load_sound(application.app_directory() / "sounds" / "click.wav"))
    , m_toggle_sound(load_sound(application.app_directory() / "sounds" / "toggle.wav"))
    , m_music(load_music(application.app_directory() / "sounds" / "music.ogg"))
    , m_star_demo
    {
        {
            .atlas    = &m_sprite_atlas,
            .button   = button_style(),
            .checkbox = checkbox_style(),
            .font     = m_font.atlas()
        },
        {
            .audio  = &application.audio(),
            .click  = m_click_sound ? &*m_click_sound : nullptr,
            .toggle = m_toggle_sound ? &*m_toggle_sound : nullptr
        }
    }
    , m_options_menu
    {
        application.audio(),
        {
            .atlas  = &m_sprite_atlas,
            .panel  = &m_sprite_atlas.find("ui/panel"),
            .shade  = &m_sprite_atlas.find("ui/shade"),
            .button = button_style(),
            .slider =
            {
                .atlas          = &m_sprite_atlas,
                .track          = &m_sprite_atlas.find("ui/slider_track"),
                .fill           = &m_sprite_atlas.find("ui/slider_fill"),
                .handle         = &m_sprite_atlas.find("ui/slider_handle"),
                .handle_hovered = &m_sprite_atlas.find("ui/slider_handle_hovered")
            },
            .checkbox = checkbox_style(),
            .font     = m_font.atlas()
        },
        {
            .click_sound  = m_click_sound ? &*m_click_sound : nullptr,
            .toggle_sound = m_toggle_sound ? &*m_toggle_sound : nullptr,
            .fullscreen   = application.fullscreen()
        }
    }
    , m_showcase(application.app_directory(), showcase)
    , m_status_text(m_font.atlas())
    , m_text_renderer({ })
    , m_sprite_renderer({ })
    , m_camera
    {
        {
            .position     = { 10.0f, 8.0f, 18.0f },
            .target       = { 0.0f, 1.5f, 0.0f },
            .aspect_ratio = 16.0f / 9.0f
        }
    }
    , m_camera_controller(m_camera, { })
{
    const std::filesystem::path shaders_directory = application.app_directory() / "shaders";

    m_text_program.create();
    m_sprite_program.create();

    graphics::opengl::ShaderStage<graphics::opengl::shader_stage_type::vertex>   vertex_shader;
    graphics::opengl::ShaderStage<graphics::opengl::shader_stage_type::fragment> fragment_shader;

    vertex_shader.create();
    fragment_shader.create();

    // The destructor doesn't run when the constructor throws.
    try
    {
        vertex_shader.compile(ShaderSource { TextFile { shaders_directory / "text.vert" } }.text());
        fragment_shader.compile(ShaderSource { TextFile { shaders_directory / "text.frag" } }.text());
        m_text_program.link(vertex_shader, fragment_shader);

        vertex_shader.compile(ShaderSource { TextFile { shaders_directory / "sprite.vert" } }.text());
        fragment_shader.compile(ShaderSource { TextFile { shaders_directory / "sprite.frag" } }.text());
        m_sprite_program.link(vertex_shader, fragment_shader);
    }
    catch (...)
    {
        fragment_shader.destroy();
        vertex_shader.destroy();
        destroy_programs();
        throw;
    }

    fragment_shader.destroy();
    vertex_shader.destroy();

    core::Logger::info("Loaded shaders from {}", core::utf8::to_string(shaders_directory));

    if (m_sprite_atlas.loaded_from_cache())
    {
        core::Logger::info("Loaded the atlas of {} sprites from {}", m_sprite_atlas.sprites().size(), core::utf8::to_string(application.user_directory() / "cache" / "sprites.png"));
    }
    else
    {
        core::Logger::info("Packed {} sprites into a {} x {} atlas", m_sprite_atlas.sprites().size(), m_sprite_atlas.width(), m_sprite_atlas.height());
    }

    // It starts under the logo.
    if (m_music)
    {
        application.audio().play_music(*m_music, { .volume = 0.5f });

        core::Logger::info("Playing the music {}", core::utf8::to_string(m_music->path()));
    }
}

Demo::~Demo()
{
    destroy_programs();
}

void Demo::resize(const int width, const int height, const float interface_scale)
{
    m_width          = width;
    m_height         = height;
    m_interface_size = { static_cast<float>(width) / interface_scale, static_cast<float>(height) / interface_scale };

    // Its glyphs filled at the new size on the screen.
    m_font.set_interface_scale(interface_scale);

    m_camera.set_aspect_ratio(static_cast<float>(width) / static_cast<float>(height));

    // The handles keep their size in interface pixels, like the rest of the interface.
    m_selection.set_viewport_height(static_cast<int>(std::lround(m_interface_size.y)));

    m_text_renderer.set_viewport_size(width, height, interface_scale);
    m_sprite_renderer.set_viewport_size(width, height, interface_scale);

    m_star_demo.arrange_again();
}

void Demo::update(platform::WindowInput& input, const std::chrono::duration<float> elapsed)
{
    m_status_text.count_frame(std::chrono::steady_clock::now());

    use_escape(input);

    // The showcase's camera, from when the scene starts to show.
    if (m_showcase.playing() && !m_showcase.update(elapsed, m_camera))
    {
        m_application.close();
    }

    // The interface gets the mouse first, so clicking it doesn't also select what is behind it. It is hidden in
    // the showcase, so it takes no input there. The menu covers everything else while it is open.
    //
    // Whether it has the input is read before it updates, and kept for the whole frame: a click on Back whose
    // press and release come in the same frame, such as a touchpad tap, closes it during its update, and the
    // press would then also reach what is behind the button.
    const bool menu_has_input = m_options_menu.has_input();

    if (!m_showcase.playing())
    {
        update_menu(input, elapsed);
    }

    m_star_demo.update(input, elapsed, m_interface_size, !m_showcase.playing() && !menu_has_input);

    // Whether the interface has the mouse or the keyboard, which the scene, the gizmo and shortcuts then leave
    // alone.
    const bool interface_has_mouse    = menu_has_input || m_star_demo.has_mouse();
    const bool interface_has_keyboard = menu_has_input || m_star_demo.has_keyboard();

    if (!m_showcase.playing())
    {
        // After the interface, so the wheel and drags that start over it, or while the menu is open, are left to
        // it.
        m_camera_controller.update(input, m_camera, interface_has_mouse);

        // K adds the camera where it is as a key at the end of the showcase.
        if (input.was_key_pressed(platform::Key::K) && !interface_has_keyboard)
        {
            m_showcase.record(m_camera);
        }
    }

    const std::optional<math::ray> ray = mouse_ray(input, interface_has_mouse);

    m_selection.update(input, ray, m_camera, m_yard.scene(), interface_has_mouse, interface_has_keyboard, !m_showcase.playing(), [this](const SceneObject& object) { return m_yard.use(object); });

    // The wanderer runs from where the mouse points on the ground, and it and the door stop while the gizmo drags them.
    m_yard.update(elapsed, ray, m_selection.holds(m_yard.wanderer().object()), m_selection.holds(m_yard.door().panel()));
}

void Demo::draw()
{
    m_renderer.begin_frame();
    m_sprite_renderer.begin_frame();
    m_text_renderer.begin_frame();

    m_yard.draw(m_renderer, m_camera, m_width, m_height);
    m_selection.draw(m_renderer, m_camera);

    m_overlay_pipeline.apply();

    // The showcase shows only the scene.
    if (m_showcase.playing())
    {
        return;
    }

    // The star's demo and its panel, in one draw call.
    m_sprite_program.bind();
    m_star_demo.draw_sprites(m_sprite_renderer);
    m_sprite_renderer.draw();

    if (m_font.atlas() != nullptr)
    {
        m_text_program.bind();

        add_status_text();
        m_star_demo.draw_text(m_text_renderer);

        // Everything added above, in one draw call.
        m_text_renderer.draw();
    }

    // The menu over everything, its sprites then its text.
    if (m_options_menu.is_open())
    {
        m_sprite_program.bind();
        m_options_menu.draw_sprites(m_sprite_renderer, m_interface_size);
        m_sprite_renderer.draw();

        if (m_font.atlas() != nullptr)
        {
            m_text_program.bind();
            m_options_menu.draw_text(m_text_renderer);
            m_text_renderer.draw();
        }
    }
}

void Demo::destroy_programs()
{
    m_sprite_program.destroy();
    m_text_program.destroy();
}

void Demo::use_escape(const platform::WindowInput& input)
{
    if (!input.was_key_pressed(platform::Key::Escape) || m_star_demo.has_keyboard())
    {
        return;
    }

    if (m_showcase.playing())
    {
        m_application.close();
    }
    else if (m_options_menu.is_open())
    {
        m_options_menu.close();
    }
    else
    {
        m_options_menu.open();

        // The star's panel isn't updated while the menu covers it, so it lets go of the mouse now.
        m_star_demo.cancel_input();
    }
}

void Demo::update_menu(const platform::WindowInput& input, const std::chrono::duration<float> elapsed)
{
    // As the window is, which F11 can have switched, and which isn't what was asked for when switching failed.
    m_options_menu.set_fullscreen(m_application.fullscreen());

    m_options_menu.update(input, elapsed, m_interface_size);

    if (m_options_menu.fullscreen_toggled())
    {
        m_application.request_fullscreen(m_options_menu.fullscreen());
    }

    if (m_options_menu.quit_requested())
    {
        m_application.close();
    }

    // Escape or Back closed it, so its volumes are saved.
    if (m_menu_was_open && !m_options_menu.is_open())
    {
        m_application.save_settings();
    }

    m_menu_was_open = m_options_menu.is_open();
}

Button::style Demo::button_style() const
{
    return
    {
        .atlas   = &m_sprite_atlas,
        .normal  = &m_sprite_atlas.find("ui/button"),
        .hovered = &m_sprite_atlas.find("ui/button_hovered"),
        .pressed = &m_sprite_atlas.find("ui/button_pressed"),
        .border  = 10.0f,
        .font    = m_font.atlas()
    };
}

Checkbox::style Demo::checkbox_style() const
{
    return
    {
        .atlas             = &m_sprite_atlas,
        .unchecked         = &m_sprite_atlas.find("ui/checkbox"),
        .unchecked_hovered = &m_sprite_atlas.find("ui/checkbox_hovered"),
        .checked           = &m_sprite_atlas.find("ui/checkbox_checked"),
        .checked_hovered   = &m_sprite_atlas.find("ui/checkbox_checked_hovered"),
        .font              = m_font.atlas()
    };
}

std::optional<Sound> Demo::load_sound(const std::filesystem::path& path)
{
    try
    {
        return Sound { path };
    }
    catch (const std::exception& exception)
    {
        core::Logger::error("No sound {}: {}", core::utf8::to_string(path.filename()), exception.what());
        return std::nullopt;
    }
}

std::optional<Music> Demo::load_music(const std::filesystem::path& path)
{
    try
    {
        return Music { path };
    }
    catch (const std::exception& exception)
    {
        core::Logger::error("No music: {}", exception.what());
        return std::nullopt;
    }
}

std::optional<math::ray> Demo::mouse_ray(const platform::WindowInput& input, const bool interface_has_mouse) const
{
    // A drag started on the gizmo keeps the mouse until it ends, even over the interface, so it sees the button
    // released wherever that happens.
    if (m_showcase.playing() || !input.has_mouse_position() || (interface_has_mouse && !m_selection.dragging()))
    {
        return std::nullopt;
    }

    return m_camera.ray_through_pixel(input.mouse_x(), input.mouse_y(), m_width, m_height);
}

void Demo::add_status_text()
{
    // Only while it shows.
    if (m_star_demo.shows_status())
    {
        m_status_text.add_status(m_text_renderer, std::format("{}\nWanderer: {}", m_selection.status(), m_yard.wanderer().activity()));
    }

    // How far the gizmo has moved or turned the selected object, beside the handle being dragged.
    if (const std::optional<Gizmo::drag_amount> amount = m_selection.dragged(m_camera))
    {
        if (const std::optional<core::vec2> point = m_camera.screen_point(amount->anchor))
        {
            const core::vec2 anchor { (point->x + 1.0f) / 2.0f * m_interface_size.x, (1.0f - point->y) / 2.0f * m_interface_size.y };

            m_status_text.add_label(m_text_renderer, amount->label(), anchor, m_interface_size);
        }
    }
}
