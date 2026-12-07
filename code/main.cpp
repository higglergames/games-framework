#include "camera.hpp"
#include "commands.hpp"
#include "framebuffer.hpp"
#include "model.hpp"
#include "opengl_functions.hpp"
#include "orbit_camera_controller.hpp"
#include "pipeline.hpp"
#include "renderer.hpp"
#include "shader_program.hpp"
#include "shader_stage.hpp"
#include "shadow_map.hpp"
#include "text_file.hpp"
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

        const ShaderStage outline_vertex_stage { opengl, ShaderStageType::Vertex, TextFile { shaders_directory / "outline.vert" } };
        const ShaderStage outline_fragment_stage { opengl, ShaderStageType::Fragment, TextFile { shaders_directory / "outline.frag" } };
        const ShaderProgram outline_program { opengl, outline_vertex_stage, outline_fragment_stage };

        const ShaderStage shadow_vertex_stage { opengl, ShaderStageType::Vertex, TextFile { shaders_directory / "shadow_depth.vert" } };
        const ShaderStage shadow_fragment_stage { opengl, ShaderStageType::Fragment, TextFile { shaders_directory / "shadow_depth.frag" } };
        const ShaderProgram shadow_program { opengl, shadow_vertex_stage, shadow_fragment_stage };

        std::println("Loaded shaders from {}", shaders_directory.string());

        const std::filesystem::path models_directory = executable_directory() / "models";

        const Model house { opengl, models_directory / "house.obj" };

        std::println("Loaded models from {}", models_directory.string());

        const Pipeline pipeline { { .depth_test = true, .cull_back_faces = true, .srgb_framebuffer = true } };

        // Outlines show through whatever is in front of them.
        const Pipeline outline_pipeline { { .depth_test = false, .cull_back_faces = false, .srgb_framebuffer = true } };

        // Scaled and moved onto the collision box under the mouse.
        const Mesh box_edges { opengl, Geometry::box_edges() };

        // Yellow, in linear color.
        constexpr core::rgb outline_color { 1.0f, 0.75f, 0.0f };

        const Renderer renderer { opengl };

        // Sunlight from above, in front and slightly to the right.
        const directional_light sun
        {
            .direction = { -0.4f, -1.0f, -0.6f },
            .color     = { 1.0f, 0.95f, 0.9f },
            .intensity = 1.0f,
            .ambient   = 0.35f
        };

        // The house stands on the origin with its door facing +z.
        const math::mat4 house_model = math::mat4::identity();

        // The sun and the house stay still, so the shadow map's view only needs fitting once.
        ShadowMap shadow_map { opengl, { } };
        shadow_map.fit(sun, house.bounds().transformed(house_model));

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
            }

            camera_controller.update(window_manager.input(), camera);

            const platform::WindowInput& input = window_manager.input();

            // The object under the mouse, found with a ray from the camera through the mouse.
            std::optional<ray_hit> hovered;

            if (input.has_mouse_position())
            {
                const auto [x, y] = mouse_screen_point(input, window_events);

                hovered = house.raycast(camera.ray_through(x, y), house_model);
            }

            if (input.was_mouse_button_pressed(platform::MouseButton::Left))
            {
                if (hovered)
                {
                    std::println("Picked {} at a distance of {:.2f}", hovered->box->name, hovered->distance);
                }
                else
                {
                    std::println("Picked nothing");
                }
            }

            // Applied before clearing, since the sRGB conversion also applies to the clear color.
            pipeline.apply();

            renderer.set_camera(camera);
            renderer.set_light(sun, shadow_map);

            // First the scene's depth as the sun sees it.
            shadow_map.begin();
            shadow_program.use();
            renderer.draw(house, house_model);

            // Then the scene from the camera, into the window, lit where the shadow map shows nothing in the way.
            Framebuffer::bind_window(opengl, window_events.width(), window_events.height());

            // A light sky blue, in linear color: (0.69, 0.77, 0.87) on screen once converted to sRGB.
            glClearColor(0.434f, 0.554f, 0.729f, 1.0f);
            Commands::clear(ClearBuffer::Color | ClearBuffer::Depth);

            shader_program.use();
            shadow_map.bind(SHADOW_MAP_UNIT);
            renderer.draw(house, house_model);

            if (hovered)
            {
                outline_pipeline.apply();
                outline_program.use();

                // The edges go from (0, 0, 0) to (1, 1, 1), so they are stretched to the box's size and moved to
                // its smallest corner, in the house's space.
                const math::aabb& bounds = hovered->box->bounds;

                renderer.draw_lines(box_edges, outline_color, house_model * math::mat4::translation(bounds.minimum) * math::mat4::scaling(bounds.size()));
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
