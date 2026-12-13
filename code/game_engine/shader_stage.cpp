#include "shader_stage.hpp"

#include "shader_bindings.hpp"

ShaderStage::ShaderStage(const OpenGLFunctions& opengl, const ShaderStageType type, const TextFile& source)
    : OpenGLObject(opengl, type)
{
    if (id() == 0)
    {
        throw std::runtime_error(std::format("Failed to create shader for '{}'", source.path().string()));
    }

    const std::string_view text = source.content();

    // GLSL needs #version before anything else, so the binding names go in right after that line. #line then
    // numbers the rest as in the file, so the compiler's errors point at the right lines.
    const std::size_t version_start = text.find("#version");

    if (version_start == std::string_view::npos)
    {
        throw std::runtime_error(std::format("Shader '{}' has no #version line", source.path().string()));
    }

    const std::size_t version_end  = text.find('\n', version_start);
    const std::size_t version_line = static_cast<std::size_t>(std::ranges::count(text.substr(0, version_start), '\n')) + 1;

    // Everything up to and including the #version line, with a line break added if the file ends there.
    const std::string      version = version_end == std::string_view::npos ? std::format("{}\n", text) : std::string { text.substr(0, version_end + 1) };
    const std::string_view body    = text.substr(version_end == std::string_view::npos ? text.size() : version_end + 1);

    const std::string definitions = std::format("{}#line {}\n", ShaderBindings::glsl_definitions(), version_line + 1);

    const std::array<const graphics::opengl::GLchar*, 3> parts   { version.data(), definitions.data(), body.data() };
    const std::array<graphics::opengl::GLint, 3>         lengths { static_cast<graphics::opengl::GLint>(version.size()), static_cast<graphics::opengl::GLint>(definitions.size()), static_cast<graphics::opengl::GLint>(body.size()) };

    opengl.shader_source(id(), static_cast<graphics::opengl::GLsizei>(parts.size()), parts.data(), lengths.data());
    opengl.compile_shader(id());

    graphics::opengl::GLint compiled = graphics::opengl::GL_FALSE;
    opengl.get_shader_iv(id(), graphics::opengl::GL_COMPILE_STATUS, &compiled);

    if (compiled == graphics::opengl::GL_FALSE)
    {
        graphics::opengl::GLint log_length = 0;
        opengl.get_shader_iv(id(), graphics::opengl::GL_INFO_LOG_LENGTH, &log_length);

        std::string log(static_cast<std::size_t>(log_length), '\0');
        opengl.get_shader_info_log(id(), log_length, nullptr, log.data());

        // The base class deletes the shader as this exception leaves the constructor.
        throw std::runtime_error(std::format("Failed to compile shader '{}':\n{}", source.path().string(), log.c_str()));
    }
}

graphics::opengl::GLuint ShaderStage::create(const OpenGLFunctions& opengl, const ShaderStageType type)
{
    return opengl.create_shader(static_cast<graphics::opengl::GLenum>(type));
}

void ShaderStage::destroy(const OpenGLFunctions& opengl, const graphics::opengl::GLuint id)
{
    opengl.delete_shader(id);
}
