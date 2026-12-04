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

#include <cstdio>
#include <exception>
#include <filesystem>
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
        constexpr int WINDOW_WIDTH  = 1280;
        constexpr int WINDOW_HEIGHT = 720;

        WindowManager window_manager { L"Games Framework", WINDOW_WIDTH, WINDOW_HEIGHT, 4, 6 };

        std::println("OpenGL {}", reinterpret_cast<const char*>(glGetString(GL_VERSION)));
        std::println("Renderer {}", reinterpret_cast<const char*>(glGetString(GL_RENDERER)));

        const OpenGLFunctions opengl;

        const std::filesystem::path shaders_directory = executable_directory() / "shaders";

        const Shader vertex_shader { opengl, ShaderType::Vertex, TextFile { shaders_directory / "simple.vert" } };
        const Shader fragment_shader { opengl, ShaderType::Fragment, TextFile { shaders_directory / "simple.frag" } };
        const ShaderProgram shader_program { opengl, vertex_shader, fragment_shader };

        std::println("Loaded shaders from {}", shaders_directory.string());

        const Mesh cube { opengl, Geometry::cube() };

        const Pipeline pipeline { { .depth_test = true } };

        const Camera camera
        {
            {
                .position     = { 1.5f, 1.2f, 2.0f },
                .target       = { 0.0f, 0.0f, 0.0f },
                .aspect_ratio = static_cast<float>(WINDOW_WIDTH) / static_cast<float>(WINDOW_HEIGHT)
            }
        };

        window_manager.window().show();

        while (window_manager.events().process())
        {
            if (window_manager.input().is_key_down(Key::Escape))
            {
                window_manager.events().request_close();
                continue;
            }

            glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
            Commands::clear();

            pipeline.apply();
            shader_program.use();
            shader_program.set_uniform("view", camera.view());
            shader_program.set_uniform("projection", camera.projection());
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
