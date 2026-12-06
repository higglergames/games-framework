#include "shader_program.hpp"

ShaderProgram::ShaderProgram(const OpenGLFunctions& opengl, const ShaderStage& vertex_stage, const ShaderStage& fragment_stage)
    : OpenGLObject(opengl)
{
    if (id() == 0)
    {
        throw std::runtime_error("Failed to create shader program");
    }

    opengl.attach_shader(id(), vertex_stage.id());
    opengl.attach_shader(id(), fragment_stage.id());
    opengl.link_program(id());

    // The linked program keeps its own copy, so the shaders can be detached and deleted on their own.
    opengl.detach_shader(id(), vertex_stage.id());
    opengl.detach_shader(id(), fragment_stage.id());

    GLint linked = GL_FALSE;
    opengl.get_program_iv(id(), GL_LINK_STATUS, &linked);

    if (linked == GL_FALSE)
    {
        GLint log_length = 0;
        opengl.get_program_iv(id(), GL_INFO_LOG_LENGTH, &log_length);

        std::string log(static_cast<std::size_t>(log_length), '\0');
        opengl.get_program_info_log(id(), log_length, nullptr, log.data());

        // The base class deletes the program as this exception leaves the constructor.
        throw std::runtime_error(std::format("Failed to link shader program:\n{}", log.c_str()));
    }
}

void ShaderProgram::use() const
{
    opengl().use_program(id());
}

void ShaderProgram::set_uniform(const char* name, const math::mat4& matrix) const
{
    const GLint location = opengl().get_uniform_location(id(), name);

    opengl().program_uniform_matrix_4fv(id(), location, 1, GL_FALSE, matrix.values.data());
}

GLuint ShaderProgram::create(const OpenGLFunctions& opengl)
{
    return opengl.create_program();
}

void ShaderProgram::destroy(const OpenGLFunctions& opengl, const GLuint id)
{
    opengl.delete_program(id);
}
