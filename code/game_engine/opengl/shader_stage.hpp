#pragma once

#include "opengl_functions.hpp"

#include "graphics/opengl/object.hpp"
#include "graphics/opengl/shader_stage_enums.hpp"
#include "graphics/opengl/shader_stage_functions.hpp"

template <graphics::opengl::shader_stage_type T>
class ShaderStage final : public graphics::opengl::Object
{
public:
    explicit ShaderStage(const OpenGLFunctions& opengl)
        : m_opengl(opengl)
    {
    }

    void compile(const std::string_view source) const
    {
        assert(_handle != 0);

        const graphics::opengl::GLchar* const text   = source.data();
        const auto                            length = static_cast<graphics::opengl::GLint>(source.size());

        m_opengl.shader_source(_handle, 1, &text, &length);
        m_opengl.compile_shader(_handle);

        graphics::opengl::GLint compiled = graphics::opengl::GL_FALSE;
        m_opengl.get_shader_iv(_handle, graphics::opengl::GL_COMPILE_STATUS, &compiled);

        if (compiled == graphics::opengl::GL_FALSE)
        {
            graphics::opengl::GLint log_length = 0;
            m_opengl.get_shader_iv(_handle, graphics::opengl::GL_INFO_LOG_LENGTH, &log_length);

            std::string log(static_cast<std::size_t>(log_length), '\0');
            m_opengl.get_shader_info_log(_handle, log_length, nullptr, log.data());

            throw std::runtime_error(log.c_str());
        }
    }

private:
    void create_handle() noexcept override
    {
        _handle = graphics::opengl::glCreateShader(std::to_underlying(T));
    }

    void destroy_handle() const noexcept override
    {
        graphics::opengl::glDeleteShader(_handle);
    }

    const OpenGLFunctions& m_opengl;
};
