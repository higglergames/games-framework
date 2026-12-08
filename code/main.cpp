#include "button.hpp"
#include "camera.hpp"
#include "commands.hpp"
#include "font_atlas.hpp"
#include "framebuffer.hpp"
#include "gizmo.hpp"
#include "model.hpp"
#include "opengl_functions.hpp"
#include "orbit_camera_controller.hpp"
#include "pipeline.hpp"
#include "renderer.hpp"
#include "scene.hpp"
#include "shader_program.hpp"
#include "shader_stage.hpp"
#include "shadow_map.hpp"
#include "sprite_atlas.hpp"
#include "sprite_renderer.hpp"
#include "text_file.hpp"
#include "text_renderer.hpp"
#include "platforms/window_manager.hpp"

namespace
{
    // The folder of the running executable. The build copies the shaders next to it.
    std::filesystem::path executable_directory()
    {
        std::wstring path(MAX_PATH, L'\0');

        while (true)
        {
            const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));

            if (length < path.size())
            {
                path.resize(length);
                return std::filesystem::path { path }.parent_path();
            }

            path.resize(path.size() * 2);
        }
    }

    // The centre of the pixel under the mouse, from -1 to 1 across the window with y going up, as
    // Camera::ray_through takes it.
    std::pair<float, float> mouse_screen_point(const platform::WindowInput& input, const platform::WindowEvents& events)
    {
        const float x = (static_cast<float>(input.mouse_x()) + 0.5f) / static_cast<float>(events.width());
        const float y = (static_cast<float>(input.mouse_y()) + 0.5f) / static_cast<float>(events.height());

        return { x * 2.0f - 1.0f, 1.0f - y * 2.0f };
    }
}

int main()
{
    try
    {
        platform::WindowManager window_manager
        {
            {
                .title   = L"Games Framework",
                .width   = 1920,
                .height  = 1080,
                .samples = 4
            }
        };

        std::println("OpenGL {}", reinterpret_cast<const char*>(glGetString(GL_VERSION)));
        std::println("Renderer {}", reinterpret_cast<const char*>(glGetString(GL_RENDERER)));

        const OpenGLFunctions opengl;

        GLint samples = 0;
        glGetIntegerv(GL_SAMPLES, &samples);
        std::println("Samples {}", samples);

        const std::filesystem::path shaders_directory = executable_directory() / "shaders";

        const ShaderStage vertex_stage { opengl, ShaderStageType::Vertex, TextFile { shaders_directory / "blinn_phong.vert" } };
        const ShaderStage fragment_stage { opengl, ShaderStageType::Fragment, TextFile { shaders_directory / "blinn_phong.frag" } };
        const ShaderProgram shader_program { opengl, vertex_stage, fragment_stage };

        const ShaderStage unlit_vertex_stage { opengl, ShaderStageType::Vertex, TextFile { shaders_directory / "unlit.vert" } };
        const ShaderStage unlit_fragment_stage { opengl, ShaderStageType::Fragment, TextFile { shaders_directory / "unlit.frag" } };
        const ShaderProgram unlit_program { opengl, unlit_vertex_stage, unlit_fragment_stage };

        const ShaderStage shadow_vertex_stage { opengl, ShaderStageType::Vertex, TextFile { shaders_directory / "shadow_depth.vert" } };
        const ShaderStage shadow_fragment_stage { opengl, ShaderStageType::Fragment, TextFile { shaders_directory / "shadow_depth.frag" } };
        const ShaderProgram shadow_program { opengl, shadow_vertex_stage, shadow_fragment_stage };

        const ShaderStage text_vertex_stage { opengl, ShaderStageType::Vertex, TextFile { shaders_directory / "text.vert" } };
        const ShaderStage text_fragment_stage { opengl, ShaderStageType::Fragment, TextFile { shaders_directory / "text.frag" } };
        const ShaderProgram text_program { opengl, text_vertex_stage, text_fragment_stage };

        const ShaderStage sprite_vertex_stage { opengl, ShaderStageType::Vertex, TextFile { shaders_directory / "sprite.vert" } };
        const ShaderStage sprite_fragment_stage { opengl, ShaderStageType::Fragment, TextFile { shaders_directory / "sprite.frag" } };
        const ShaderProgram sprite_program { opengl, sprite_vertex_stage, sprite_fragment_stage };

        std::println("Loaded shaders from {}", shaders_directory.string());

        const std::filesystem::path models_directory = executable_directory() / "models";

        const Model house { opengl, models_directory / "house.obj" };

        std::println("Loaded models from {}", models_directory.string());

        // The font text will be drawn with, which fonts/default.ttf in the repository holds. The app still runs
        // without one, so a fresh checkout works before a font is added.
        const std::filesystem::path font_path = executable_directory() / "fonts" / "default.ttf";

        const FontAtlas::settings font_settings { .pixel_size = 20.0f };

        // The atlas made from the font, kept beside the app so later starts don't read the font again.
        const std::filesystem::path font_cache_path = executable_directory() / "cache" / std::format("{}_{}px.png", font_path.stem().string(), font_settings.pixel_size);

        std::optional<FontAtlas> font_atlas;

        if (std::filesystem::exists(font_path))
        {
            font_atlas.emplace(opengl, BinaryFile { font_path }, font_settings, font_cache_path);

            if (font_atlas->loaded_from_cache())
            {
                std::println("Loaded the atlas of font {} from {}", font_path.string(), font_cache_path.string());
            }
            else
            {
                std::println("Made the atlas of font {}", font_path.string());
            }
        }
        else
        {
            std::println("No font at {}, so there will be no text", font_path.string());
        }

        // The images in the sprites folder, packed into one texture, kept beside the app so later starts don't
        // pack them again.
        const std::filesystem::path sprites_directory = executable_directory() / "sprites";
        const std::filesystem::path sprite_cache_path  = executable_directory() / "cache" / "sprites.png";

        const SpriteAtlas sprite_atlas { opengl, sprites_directory, sprite_cache_path, { } };

        if (sprite_atlas.loaded_from_cache())
        {
            std::println("Loaded the atlas of {} sprites from {}", sprite_atlas.sprites().size(), sprite_cache_path.string());
        }
        else
        {
            std::println("Packed {} sprites from {} into a {} x {} atlas", sprite_atlas.sprites().size(), sprites_directory.string(), sprite_atlas.width(), sprite_atlas.height());
        }

        // The sprites the demo in the bottom left corner draws.
        const SpriteAtlas::sprite& panel_sprite = sprite_atlas.find("ui/panel");
        const SpriteAtlas::sprite& heart_sprite = sprite_atlas.find("icons/heart");
        const SpriteAtlas::sprite& coin_sprite  = sprite_atlas.find("icons/coin");
        const SpriteAtlas::sprite& gem_sprite   = sprite_atlas.find("icons/gem");
        const SpriteAtlas::sprite& star_sprite  = sprite_atlas.find("icons/star");
        const SpriteAtlas::sprite& arrow_sprite = sprite_atlas.find("icons/arrow");

        // Above the panel, it stops and starts the star.
        const Button::style button_style
        {
            .normal  = &sprite_atlas.find("ui/button"),
            .hovered = &sprite_atlas.find("ui/button_hovered"),
            .pressed = &sprite_atlas.find("ui/button_pressed"),
            .border  = 10.0f
        };

        Button star_button { { .label = "Stop the star", .size = { 160.0f, 40.0f } }, button_style };

        // The house's objects, each placed where the model file put it, which stands the house on the origin
        // with its door facing +z.
        Scene scene;
        scene.add(house);

        const Pipeline pipeline { { .depth_test = true, .cull_back_faces = true, .srgb_framebuffer = true } };

        // Outlines show through whatever is in front of them.
        const Pipeline outline_pipeline { { .depth_test = false, .cull_back_faces = false, .srgb_framebuffer = true } };

        // The gizmo is drawn over a cleared depth buffer, so it shows in front of the scene while its own handles
        // still hide each other. Its rings are seen from inside too, so no faces are culled.
        const Pipeline gizmo_pipeline { { .depth_test = true, .cull_back_faces = false, .srgb_framebuffer = true } };

        // Sprites and text go over everything, with their partly covered edge pixels blended into what is behind.
        const Pipeline overlay_pipeline { { .depth_test = false, .cull_back_faces = false, .srgb_framebuffer = true, .alpha_blending = true } };

        // Scaled and moved onto the box of the object under the mouse, and of the selected object.
        const Mesh box_edges { opengl, Geometry::box_edges() };

        // Yellow and white, in linear color.
        constexpr core::rgb hovered_color  { 1.0f, 0.75f, 0.0f };
        constexpr core::rgb selected_color { 1.0f, 1.0f, 1.0f };

        const Renderer renderer { opengl };

        // Sunlight from above, in front and slightly to the right.
        const directional_light sun
        {
            .direction = { -0.4f, -1.0f, -0.6f },
            .color     = { 1.0f, 0.95f, 0.9f },
            .intensity = 1.0f,
            .ambient   = 0.35f
        };

        // Fitted around the scene every frame, since the gizmo can move objects.
        ShadowMap shadow_map { opengl, { } };

        // The shadow map is read from texture unit 0, as the lit shader's layout(binding = 0) says.
        constexpr GLuint SHADOW_MAP_UNIT = 0;

        const platform::WindowEvents& window_events = window_manager.events();

        const auto window_aspect_ratio = [&window_events]
        {
            return static_cast<float>(window_events.width()) / static_cast<float>(window_events.height());
        };

        Camera camera
        {
            {
                .position     = { 10.0f, 8.0f, 18.0f },
                .target       = { 0.0f, 1.5f, 0.0f },
                .aspect_ratio = window_aspect_ratio()
            }
        };

        // Middle mouse drag orbits, Shift + middle mouse drag pans and the wheel zooms.
        OrbitCameraController camera_controller { camera, { } };

        // Left click selects the object under the mouse, and the gizmo moves or turns it.
        Gizmo        gizmo { opengl, { } };
        SceneObject* selected { };

        gizmo.set_viewport_height(window_events.height());

        TextRenderer text_renderer { opengl, { } };
        text_renderer.set_viewport_size(window_events.width(), window_events.height());

        SpriteRenderer sprite_renderer { opengl, { } };
        sprite_renderer.set_viewport_size(window_events.width(), window_events.height());

        // The star in the demo turns once every 4 seconds while it spins.
        constexpr float STAR_TURNS_PER_SECOND = 0.25f;

        float star_angle    = 0.0f;
        bool  star_spinning = true;
        auto  last_frame    = std::chrono::steady_clock::now();

        // White with a black shadow one pixel down and right, so it reads on the sky and the grass alike. In
        // linear color.
        constexpr core::rgb text_color        { 1.0f, 1.0f, 1.0f };
        constexpr core::rgb text_shadow_color { 0.0f, 0.0f, 0.0f };

        const math::vec2 status_position { 16.0f, 12.0f };
        const math::vec2 shadow_offset   { 1.0f, 1.0f };

        // Frames are counted for half a second at a time, which keeps the number steady enough to read.
        constexpr std::chrono::duration<float> FRAME_RATE_PERIOD { 0.5f };

        auto  frame_count_start = std::chrono::steady_clock::now();
        int   frame_count       = 0;
        float frames_per_second = 0.0f;

        // Draws the object's box as lines, turned and moved with the object. The edges go from (0, 0, 0) to
        // (1, 1, 1), so they are stretched to the box's size and moved to its smallest corner, in the model's
        // space.
        const auto draw_box = [&renderer, &box_edges](const SceneObject& object, const core::rgb& color)
        {
            const math::aabb& bounds = object.bounds();

            renderer.draw_unlit(box_edges, Primitive::Lines, color, object.transform() * math::mat4::translation(bounds.minimum) * math::mat4::scaling(bounds.size()));
        };

        window_manager.window().show();

        while (window_manager.events().process())
        {
            if (window_manager.input().is_key_down(platform::Key::Escape))
            {
                window_manager.events().request_close();
                continue;
            }

            if (window_events.was_resized())
            {
                camera.set_aspect_ratio(window_aspect_ratio());
                gizmo.set_viewport_height(window_events.height());
                text_renderer.set_viewport_size(window_events.width(), window_events.height());
                sprite_renderer.set_viewport_size(window_events.width(), window_events.height());
            }

            camera_controller.update(window_manager.input(), camera);

            ++frame_count;

            if (const std::chrono::duration<float> counted = std::chrono::steady_clock::now() - frame_count_start; counted >= FRAME_RATE_PERIOD)
            {
                frames_per_second = static_cast<float>(frame_count) / counted.count();
                frame_count       = 0;
                frame_count_start = std::chrono::steady_clock::now();
            }

            const platform::WindowInput& input = window_manager.input();

            const auto  now           = std::chrono::steady_clock::now();
            const float frame_seconds = std::chrono::duration<float> { now - last_frame }.count();

            last_frame = now;

            // Where the demo's panel goes, in the bottom left corner, and the button above it.
            const math::vec2 panel_corner { 16.0f, static_cast<float>(window_events.height()) - 16.0f - static_cast<float>(panel_sprite.height) };

            star_button.set_position({ panel_corner.x, panel_corner.y - 12.0f - 40.0f });

            // The button gets the mouse first, so clicking it doesn't also select what is behind it.
            if (star_button.update(input))
            {
                star_spinning = !star_spinning;
                star_button.set_label(star_spinning ? "Stop the star" : "Spin the star");
            }

            if (star_spinning)
            {
                star_angle = std::fmod(star_angle + frame_seconds * STAR_TURNS_PER_SECOND * 2.0f * std::numbers::pi_v<float>, 2.0f * std::numbers::pi_v<float>);
            }

            // From the camera through the mouse.
            std::optional<math::ray> mouse_ray;

            if (input.has_mouse_position() && !star_button.has_mouse())
            {
                const auto [x, y] = mouse_screen_point(input, window_events);

                mouse_ray = camera.ray_through(x, y);
            }

            // The gizmo gets the mouse first, so grabbing a handle doesn't also select what is behind it.
            const bool gizmo_has_mouse = selected != nullptr && !star_button.has_mouse() && gizmo.update(input, mouse_ray, camera, *selected);

            // The object under the mouse.
            std::optional<ray_hit> hovered;

            if (mouse_ray && !gizmo_has_mouse)
            {
                hovered = scene.raycast(*mouse_ray);
            }

            if (!gizmo_has_mouse && !star_button.has_mouse() && input.was_mouse_button_pressed(platform::MouseButton::Left))
            {
                selected = hovered ? hovered->object : nullptr;

                if (selected != nullptr)
                {
                    std::println("Selected {} at a distance of {:.2f}", selected->name(), hovered->distance);
                }
                else
                {
                    std::println("Selected nothing");
                }
            }

            shadow_map.fit(sun, scene.bounds());

            // Applied before clearing, since the sRGB conversion also applies to the clear color.
            pipeline.apply();

            renderer.set_camera(camera);
            renderer.set_light(sun, shadow_map);

            // First the scene's depth as the sun sees it.
            shadow_map.begin();
            shadow_program.use();
            renderer.draw(scene);

            // Then the scene from the camera, into the window, lit where the shadow map shows nothing in the way.
            Framebuffer::bind_window(opengl, window_events.width(), window_events.height());

            // A light sky blue, in linear color: (0.69, 0.77, 0.87) on screen once converted to sRGB.
            glClearColor(0.434f, 0.554f, 0.729f, 1.0f);
            Commands::clear(ClearBuffer::Color | ClearBuffer::Depth);

            shader_program.use();
            shadow_map.bind(SHADOW_MAP_UNIT);
            renderer.draw(scene);

            outline_pipeline.apply();
            unlit_program.use();

            if (selected != nullptr)
            {
                draw_box(*selected, selected_color);
            }

            if (hovered && hovered->object != selected)
            {
                draw_box(*hovered->object, hovered_color);
            }

            if (selected != nullptr)
            {
                gizmo_pipeline.apply();
                Commands::clear(ClearBuffer::Depth);

                gizmo.draw(renderer, camera, *selected);
            }

            overlay_pipeline.apply();

            // The demo: a panel in the bottom left corner with icons on it, a turning star beside it, an arrow,
            // mirrored, pointing at the panel, and the button above it.
            {
                const float panel_middle = panel_corner.y + static_cast<float>(panel_sprite.height) / 2.0f;

                const std::array<SpriteRenderer::sprite_draw, 6> demo
                {{
                    { .sprite = &panel_sprite, .placement = { .position = panel_corner, .pivot = { 0.0f, 0.0f } } },
                    { .sprite = &heart_sprite, .placement = { .position = { panel_corner.x + 40.0f, panel_middle } } },
                    { .sprite = &coin_sprite,  .placement = { .position = { panel_corner.x + 100.0f, panel_middle } } },
                    { .sprite = &gem_sprite,   .placement = { .position = { panel_corner.x + 160.0f, panel_middle } } },
                    { .sprite = &star_sprite,  .placement = { .position = { panel_corner.x + 250.0f, panel_middle }, .rotation = star_angle } },
                    { .sprite = &arrow_sprite, .placement = { .position = { panel_corner.x + 320.0f, panel_middle }, .scale = { -1.0f, 1.0f } } }
                }};

                sprite_program.use();
                sprite_renderer.draw(sprite_atlas, demo);
                star_button.draw(sprite_renderer, sprite_atlas);
            }

            if (font_atlas)
            {
                text_program.use();

                const std::string status = std::format("{:.0f} FPS\nGizmo: {}\nSelected: {}\nHovered: {}",
                    frames_per_second,
                    gizmo.mode() == GizmoMode::Translate ? "move (W)" : "rotate (E)",
                    selected != nullptr ? selected->name() : "nothing",
                    hovered ? hovered->object->name() : "nothing");

                text_renderer.draw(*font_atlas, status, status_position + shadow_offset, text_shadow_color);
                text_renderer.draw(*font_atlas, status, status_position, text_color);

                star_button.draw_label(text_renderer, *font_atlas);
            }

            window_manager.context().swap_buffers();
        }
    }
    catch (const std::exception& exception)
    {
        std::println(stderr, "{}", exception.what());
        return 1;
    }

    return 0;
}
