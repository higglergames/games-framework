#include "shader.hpp"

#include <format>
#include <stdexcept>
#include <string>

Shader::Shader(const OpenGLFunctions& opengl, ShaderType type, const TextFile& source)
    : m_opengl(opengl)
    , m_id(opengl.create_shader(static_cast<GLenum>(type)))
{
    if (m_id == 0)
    {
        throw std::runtime_error(std::format("Failed to create shader for '{}'", source.path().string()));
    }

    const GLchar* text   = source.content().data();
    const GLint   length = static_cast<GLint>(source.content().size());

    m_opengl.shader_source(m_id, 1, &text, &length);
    m_opengl.compile_shader(m_id);

    GLint compiled = GL_FALSE;
    m_opengl.get_shader_iv(m_id, GL_COMPILE_STATUS, &compiled);

    if (compiled == GL_FALSE)
    {
        GLint log_length = 0;
        m_opengl.get_shader_iv(m_id, GL_INFO_LOG_LENGTH, &log_length);

        std::string log(static_cast<std::size_t>(log_length), '\0');
        m_opengl.get_shader_info_log(m_id, log_length, nullptr, log.data());
        m_opengl.delete_shader(m_id);

        throw std::runtime_error(std::format("Failed to compile shader '{}':\n{}", source.path().string(), log.c_str()));
    }
}

Shader::~Shader()
{
    m_opengl.delete_shader(m_id);
}

GLuint Shader::id() const
{
    return m_id;
}
