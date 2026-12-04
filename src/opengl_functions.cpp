#include "opengl_functions.hpp"

#include <cstdint>
#include <format>
#include <stdexcept>

namespace
{
    template <typename Function>
    void load(Function& function, const char* name)
    {
        const PROC address = wglGetProcAddress(name);

        // Some drivers return 1, 2, 3 or -1 instead of nullptr for a missing function.
        const auto value = reinterpret_cast<std::intptr_t>(address);

        if (value == 0 || value == 1 || value == 2 || value == 3 || value == -1)
        {
            throw std::runtime_error(std::format("Failed to load OpenGL function {}", name));
        }

        function = reinterpret_cast<Function>(address);
    }
}

OpenGLFunctions::OpenGLFunctions()
{
    load(create_shader,        "glCreateShader");
    load(shader_source,        "glShaderSource");
    load(compile_shader,       "glCompileShader");
    load(get_shader_iv,        "glGetShaderiv");
    load(get_shader_info_log,  "glGetShaderInfoLog");
    load(delete_shader,        "glDeleteShader");

    load(create_program,       "glCreateProgram");
    load(attach_shader,        "glAttachShader");
    load(detach_shader,        "glDetachShader");
    load(link_program,         "glLinkProgram");
    load(get_program_iv,       "glGetProgramiv");
    load(get_program_info_log, "glGetProgramInfoLog");
    load(use_program,          "glUseProgram");
    load(delete_program,       "glDeleteProgram");
}
