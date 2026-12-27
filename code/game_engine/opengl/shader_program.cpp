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

    graphics::opengl::GLint linked = graphics::opengl::GL_FALSE;
    opengl.get_program_iv(id(), graphics::opengl::GL_LINK_STATUS, &linked);

    if (linked == graphics::opengl::GL_FALSE)
    {
        graphics::opengl::GLint log_length = 0;
        opengl.get_program_iv(id(), graphics::opengl::GL_INFO_LOG_LENGTH, &log_length);

        std::string log(static_cast<std::size_t>(log_length), '\0');
        opengl.get_program_info_log(id(), log_length, nullptr, log.data());

        // The base class deletes the program as this exception leaves the constructor.
        throw std::runtime_error(std::format("Failed to link shader program:\n{}", log.c_str()));
    }
}

ShaderProgram::ShaderProgram(const OpenGLFunctions& opengl, const std::filesystem::path& vertex_path, const std::filesystem::path& fragment_path)
    : ShaderProgram(opengl, ShaderStage { opengl, graphics::opengl::shader_stage_type::vertex, TextFile { vertex_path } }, ShaderStage { opengl, graphics::opengl::shader_stage_type::fragment, TextFile { fragment_path } })
{
}

void ShaderProgram::use() const
{
    opengl().use_program(id());
}

graphics::opengl::GLuint ShaderProgram::create(const OpenGLFunctions& opengl)
{
    return opengl.create_program();
}

void ShaderProgram::destroy(const OpenGLFunctions& opengl, const graphics::opengl::GLuint id)
{
    opengl.delete_program(id);
}
