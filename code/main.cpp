#include "camera.hpp"
#include "commands.hpp"
#include "geometry.hpp"
#include "mesh.hpp"
#include "obj_file.hpp"
#include "opengl_functions.hpp"
#include "pipeline.hpp"
#include "renderer.hpp"
#include "shader.hpp"
#include "shader_program.hpp"
#include "text_file.hpp"
#include "window_manager.hpp"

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
}

int main()
{
    try
    {
        WindowManager window_manager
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

        const Shader vertex_shader { opengl, ShaderType::Vertex, TextFile { shaders_directory / "blinn_phong.vert" } };
        const Shader fragment_shader { opengl, ShaderType::Fragment, TextFile { shaders_directory / "blinn_phong.frag" } };
        const ShaderProgram shader_program { opengl, vertex_shader, fragment_shader };

        std::println("Loaded shaders from {}", shaders_directory.string());

        const Mesh cube { opengl, Geometry::cube() };
        const Mesh sphere { opengl, Geometry::sphere(48, 24) };

        const std::filesystem::path models_directory = executable_directory() / "models";

        const Mesh torus { opengl, ObjFile { TextFile { models_directory / "torus.obj" } }.geometry() };

        std::println("Loaded models from {}", models_directory.string());

        const Pipeline pipeline { { .depth_test = true } };

        const Renderer renderer { opengl };

        // Sunlight from above, in front and slightly to the right.
        const directional_light sun
        {
            .direction = { -0.4f, -1.0f, -0.6f },
            .color     = { 1.0f, 0.95f, 0.9f },
            .intensity = 1.0f,
            .ambient   = 0.15f
        };

        const material cube_material
        {
            .diffuse   = { 0.9f, 0.45f, 0.1f },
            .specular  = { 1.0f, 1.0f, 1.0f },
            .shininess = 64.0f
        };

        const material sphere_material
        {
            .diffuse   = { 0.15f, 0.35f, 0.85f },
            .specular  = { 1.0f, 1.0f, 1.0f },
            .shininess = 64.0f
        };

        const material torus_material
        {
            .diffuse   = { 0.85f, 0.7f, 0.2f },
            .specular  = { 1.0f, 0.9f, 0.6f },
            .shininess = 96.0f
        };

        // The cube on the left, the torus loaded from a file in the middle and the sphere on the right.
        const mat4 cube_offset  = mat4::translation({ -1.5f, 0.0f, 0.0f });
        const mat4 torus_model  = mat4::identity();
        const mat4 sphere_model = mat4::translation({  1.5f, 0.0f, 0.0f });

        const WindowEvents& window_events = window_manager.events();

        const auto window_aspect_ratio = [&window_events]
        {
            return static_cast<float>(window_events.width()) / static_cast<float>(window_events.height());
        };

        Camera camera
        {
            {
                .position     = { 0.0f, 2.0f, 4.5f },
                .target       = { 0.0f, 0.0f, 0.0f },
                .aspect_ratio = window_aspect_ratio()
            }
        };

        // The cube turns 45 degrees a second, based on time so the speed doesn't depend on the frame rate.
        constexpr float CUBE_ROTATION_SPEED = std::numbers::pi_v<float> / 4.0f;

        const auto start_time = std::chrono::steady_clock::now();

        window_manager.window().show();

        while (window_manager.events().process())
        {
            if (window_manager.input().is_key_down(Key::Escape))
            {
                window_manager.events().request_close();
                continue;
            }

            if (window_events.was_resized())
            {
                Commands::set_viewport(window_events.width(), window_events.height());
                camera.set_aspect_ratio(window_aspect_ratio());
            }

            const float elapsed_seconds = std::chrono::duration<float> { std::chrono::steady_clock::now() - start_time }.count();
            const mat4  cube_model      = cube_offset * mat4::rotation_y(elapsed_seconds * CUBE_ROTATION_SPEED);

            glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
            Commands::clear(ClearBuffer::Color | ClearBuffer::Depth);

            pipeline.apply();
            shader_program.use();

            renderer.set_camera(camera);
            renderer.set_light(sun);
            renderer.draw(cube, cube_material, cube_model);
            renderer.draw(torus, torus_material, torus_model);
            renderer.draw(sphere, sphere_material, sphere_model);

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
