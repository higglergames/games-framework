#include "shader_stage.hpp"

ShaderStage::ShaderStage(const OpenGLFunctions& opengl, const ShaderStageType type, const TextFile& source)
    : OpenGLObject(opengl, type)
{
    if (id() == 0)
    {
        throw std::runtime_error(std::format("Failed to create shader for '{}'", source.path().string()));
    }

    const GLchar* text   = source.content().data();
    const GLint   length = static_cast<GLint>(source.content().size());

    opengl.shader_source(id(), 1, &text, &length);
    opengl.compile_shader(id());

    GLint compiled = GL_FALSE;
    opengl.get_shader_iv(id(), GL_COMPILE_STATUS, &compiled);

    if (compiled == GL_FALSE)
    {
        GLint log_length = 0;
        opengl.get_shader_iv(id(), GL_INFO_LOG_LENGTH, &log_length);

        std::string log(static_cast<std::size_t>(log_length), '\0');
        opengl.get_shader_info_log(id(), log_length, nullptr, log.data());

        // The base class deletes the shader as this exception leaves the constructor.
        throw std::runtime_error(std::format("Failed to compile shader '{}':\n{}", source.path().string(), log.c_str()));
    }
}

GLuint ShaderStage::create(const OpenGLFunctions& opengl, const ShaderStageType type)
{
    return opengl.create_shader(static_cast<GLenum>(type));
}

void ShaderStage::destroy(const OpenGLFunctions& opengl, const GLuint id)
{
    opengl.delete_shader(id);
}
