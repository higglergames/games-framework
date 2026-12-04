#include "camera.hpp"
#include "commands.hpp"
#include "geometry.hpp"
#include "mesh.hpp"
#include "opengl_functions.hpp"
#include "pipeline.hpp"
#include "shader.hpp"
#include "shader_program.hpp"
#include "text_file.hpp"
#include "window_manager.hpp"

#include <chrono>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <numbers>
#include <print>
#include <string>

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
        constexpr int WINDOW_WIDTH  = 1920;
        constexpr int WINDOW_HEIGHT = 1080;
        constexpr int SAMPLES       = 4;

        WindowManager window_manager { L"Games Framework", WINDOW_WIDTH, WINDOW_HEIGHT, 4, 6, SAMPLES };

        std::println("OpenGL {}", reinterpret_cast<const char*>(glGetString(GL_VERSION)));
        std::println("Renderer {}", reinterpret_cast<const char*>(glGetString(GL_RENDERER)));

        const OpenGLFunctions opengl;

        GLint samples = 0;
        glGetIntegerv(GL_SAMPLES, &samples);
        std::println("Samples {}", samples);

        const std::filesystem::path shaders_directory = executable_directory() / "shaders";

        const Shader vertex_shader { opengl, ShaderType::Vertex, TextFile { shaders_directory / "simple.vert" } };
        const Shader fragment_shader { opengl, ShaderType::Fragment, TextFile { shaders_directory / "simple.frag" } };
        const ShaderProgram shader_program { opengl, vertex_shader, fragment_shader };

        std::println("Loaded shaders from {}", shaders_directory.string());

        const Mesh cube { opengl, Geometry::cube() };

        const Pipeline pipeline { { .depth_test = true } };

        const WindowEvents& window_events = window_manager.events();

        const auto window_aspect_ratio = [&window_events]
        {
            return static_cast<float>(window_events.width()) / static_cast<float>(window_events.height());
        };

        Camera camera
        {
            {
                .position     = { 1.5f, 1.2f, 2.0f },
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
            const Matrix4 cube_model    = Matrix4::rotation_y(elapsed_seconds * CUBE_ROTATION_SPEED);

            glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
            Commands::clear();

            pipeline.apply();
            shader_program.use();
            shader_program.set_uniform("view", camera.view());
            shader_program.set_uniform("projection", camera.projection());
            shader_program.set_uniform("model", cube_model);
            cube.draw();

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
