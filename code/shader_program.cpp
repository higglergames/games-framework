#include "shader_program.hpp"

#include <format>
#include <stdexcept>
#include <string>

ShaderProgram::ShaderProgram(const OpenGLFunctions& opengl, const Shader& vertex_shader, const Shader& fragment_shader)
    : m_opengl(opengl)
    , m_id(opengl.create_program())
{
    if (m_id == 0)
    {
        throw std::runtime_error("Failed to create shader program");
    }

    m_opengl.attach_shader(m_id, vertex_shader.id());
    m_opengl.attach_shader(m_id, fragment_shader.id());
    m_opengl.link_program(m_id);

    // The linked program keeps its own copy, so the shaders can be detached and deleted on their own.
    m_opengl.detach_shader(m_id, vertex_shader.id());
    m_opengl.detach_shader(m_id, fragment_shader.id());

    GLint linked = GL_FALSE;
    m_opengl.get_program_iv(m_id, GL_LINK_STATUS, &linked);

    if (linked == GL_FALSE)
    {
        GLint log_length = 0;
        m_opengl.get_program_iv(m_id, GL_INFO_LOG_LENGTH, &log_length);

        std::string log(static_cast<std::size_t>(log_length), '\0');
        m_opengl.get_program_info_log(m_id, log_length, nullptr, log.data());
        m_opengl.delete_program(m_id);

        throw std::runtime_error(std::format("Failed to link shader program:\n{}", log.c_str()));
    }
}

ShaderProgram::~ShaderProgram()
{
    m_opengl.delete_program(m_id);
}

void ShaderProgram::use() const
{
    m_opengl.use_program(m_id);
}

void ShaderProgram::set_uniform(const char* name, const Matrix4& matrix) const
{
    const GLint location = m_opengl.get_uniform_location(m_id, name);

    m_opengl.program_uniform_matrix_4fv(m_id, location, 1, GL_FALSE, matrix.data());
}
