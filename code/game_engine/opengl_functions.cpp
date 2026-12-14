#include "opengl_functions.hpp"

#include "graphics/opengl/commands_functions.hpp"
#include "graphics/opengl/pipeline_functions.hpp"

namespace
{
    // Whether wglGetProcAddress found the function. Some drivers return 1, 2, 3 or -1 instead of nullptr for a
    // missing one.
    bool found(const PROC address)
    {
        const auto value = reinterpret_cast<std::intptr_t>(address);

        return value != 0 && value != 1 && value != 2 && value != 3 && value != -1;
    }

    template <typename Function>
    void load(Function& function, const char* name)
    {
        PROC address = wglGetProcAddress(name);

        // wglGetProcAddress only knows the functions above OpenGL 1.1. The 1.1 ones are exported by opengl32.dll,
        // which is loaded while there is an OpenGL context.
        if (!found(address))
        {
            address = GetProcAddress(GetModuleHandleW(L"opengl32.dll"), name);
        }

        if (!found(address))
        {
            throw std::runtime_error(std::format("Failed to load OpenGL function {}", name));
        }

        function = reinterpret_cast<Function>(address);
    }
}

OpenGLFunctions::OpenGLFunctions()
{
    load(graphics::opengl::glBlendFuncSeparate, "glBlendFuncSeparate");
    load(graphics::opengl::glClear,             "glClear");
    load(graphics::opengl::glClearColor,        "glClearColor");
    load(delete_textures, "glDeleteTextures");
    load(graphics::opengl::glDisable, "glDisable");
    load(graphics::opengl::glDrawArrays, "glDrawArrays");
    load(graphics::opengl::glDrawElements, "glDrawElements");
    load(graphics::opengl::glEnable, "glEnable");
    load(get_integer_v,   "glGetIntegerv");
    load(get_string,      "glGetString");
    load(pixel_store_i,   "glPixelStorei");
    load(graphics::opengl::glViewport, "glViewport");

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

    load(create_buffers,        "glCreateBuffers");
    load(named_buffer_storage,  "glNamedBufferStorage");
    load(named_buffer_sub_data, "glNamedBufferSubData");
    load(bind_buffer_base,      "glBindBufferBase");
    load(delete_buffers,        "glDeleteBuffers");

    load(create_vertex_arrays,        "glCreateVertexArrays");
    load(bind_vertex_array,           "glBindVertexArray");
    load(vertex_array_vertex_buffer,  "glVertexArrayVertexBuffer");
    load(vertex_array_element_buffer, "glVertexArrayElementBuffer");
    load(enable_vertex_array_attrib,  "glEnableVertexArrayAttrib");
    load(vertex_array_attrib_format,  "glVertexArrayAttribFormat");
    load(vertex_array_attrib_binding, "glVertexArrayAttribBinding");
    load(delete_vertex_arrays,        "glDeleteVertexArrays");

    load(create_textures,         "glCreateTextures");
    load(texture_storage_2d,      "glTextureStorage2D");
    load(texture_sub_image_2d,    "glTextureSubImage2D");
    load(generate_texture_mipmap, "glGenerateTextureMipmap");
    load(bind_texture_unit,       "glBindTextureUnit");

    load(create_samplers,     "glCreateSamplers");
    load(sampler_parameter_i, "glSamplerParameteri");
    load(bind_sampler,        "glBindSampler");
    load(delete_samplers,     "glDeleteSamplers");

    load(create_renderbuffers,                   "glCreateRenderbuffers");
    load(named_renderbuffer_storage_multisample, "glNamedRenderbufferStorageMultisample");
    load(delete_renderbuffers,                   "glDeleteRenderbuffers");

    load(create_framebuffers,                "glCreateFramebuffers");
    load(named_framebuffer_texture,          "glNamedFramebufferTexture");
    load(named_framebuffer_renderbuffer,     "glNamedFramebufferRenderbuffer");
    load(named_framebuffer_draw_buffers,     "glNamedFramebufferDrawBuffers");
    load(named_framebuffer_read_buffer,      "glNamedFramebufferReadBuffer");
    load(check_named_framebuffer_status,     "glCheckNamedFramebufferStatus");
    load(get_named_framebuffer_parameter_iv, "glGetNamedFramebufferParameteriv");
    load(bind_framebuffer,                   "glBindFramebuffer");
    load(blit_named_framebuffer,             "glBlitNamedFramebuffer");
    load(delete_framebuffers,                "glDeleteFramebuffers");

    load(debug_message_callback, "glDebugMessageCallback");
    load(debug_message_control,  "glDebugMessageControl");
}
