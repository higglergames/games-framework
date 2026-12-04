#include "window_manager.hpp"

#include <GL/gl.h>

#include <cstdio>
#include <exception>
#include <print>

int main()
{
    try
    {
        WindowManager window_manager { L"Games Framework", 1280, 720, 4, 6 };

        std::println("OpenGL {}", reinterpret_cast<const char*>(glGetString(GL_VERSION)));
        std::println("Renderer {}", reinterpret_cast<const char*>(glGetString(GL_RENDERER)));

        window_manager.window().show();

        while (window_manager.events().process())
        {
            if (window_manager.input().is_key_down(Key::Escape))
            {
                window_manager.events().request_close();
                continue;
            }

            glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);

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
