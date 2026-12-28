#include "shader_stage.hpp"

#include "shader_bindings.hpp"

#include "core/utf8.hpp"

ShaderStage::ShaderStage(const OpenGLFunctions& opengl, const graphics::opengl::shader_stage_type type, const TextFile& source)
    : OpenGLObject(opengl, type)
{
    if (id() == 0)
    {
        throw std::runtime_error(std::format("Failed to create shader for '{}'", core::utf8::to_string(source.path())));
    }

    const assembled shader = assemble(source);

    const graphics::opengl::GLchar* const text   = shader.text.data();
    const auto                            length = static_cast<graphics::opengl::GLint>(shader.text.size());

    opengl.shader_source(id(), 1, &text, &length);
    opengl.compile_shader(id());

    graphics::opengl::GLint compiled = graphics::opengl::GL_FALSE;
    opengl.get_shader_iv(id(), graphics::opengl::GL_COMPILE_STATUS, &compiled);

    if (compiled == graphics::opengl::GL_FALSE)
    {
        auto log_length = 0;
        opengl.get_shader_iv(id(), graphics::opengl::GL_INFO_LOG_LENGTH, &log_length);

        std::string log(static_cast<std::size_t>(log_length), '\0');
        opengl.get_shader_info_log(id(), log_length, nullptr, log.data());

        // Which file each source number in the log is.
        std::string sources;

        for (std::size_t index = 0; index < shader.included.size(); ++index)
        {
            sources += std::format("{}source {} is {}", index == 0 ? "The log's source 0 is the shader, " : ", ", index + 1, shader.included[index]);
        }

        // The base class deletes the shader as this exception leaves the constructor.
        throw std::runtime_error(std::format("Failed to compile shader '{}':\n{}{}", core::utf8::to_string(source.path()), log.c_str(), sources));
    }
}

ShaderStage::assembled ShaderStage::assemble(const TextFile& source)
{
    const std::string_view text = source.content();

    // GLSL needs #version before anything else, so the binding names go in right after that line. #line then
    // numbers the rest as in the file, so the compiler's errors point at the right lines.
    const std::size_t version_start = text.find("#version");

    if (version_start == std::string_view::npos)
    {
        throw std::runtime_error(std::format("Shader '{}' has no #version line", core::utf8::to_string(source.path())));
    }

    const std::size_t version_end = text.find('\n', version_start);
    std::size_t       line        = static_cast<std::size_t>(std::ranges::count(text.substr(0, version_start), '\n')) + 1;

    assembled shader;

    // Everything up to and including the #version line, with a line break added if the file ends there.
    shader.text = version_end == std::string_view::npos ? std::format("{}\n", text) : std::string { text.substr(0, version_end + 1) };
    shader.text += std::format("{}#line {} 0\n", ShaderBindings::glsl_definitions(), line + 1);

    std::string_view body = text.substr(version_end == std::string_view::npos ? text.size() : version_end + 1);

    // The rest a line at a time. Each line is kept or replaced by one line, or by a file that #line numbers on
    // its own, so the shader's lines keep their numbers.
    while (!body.empty())
    {
        ++line;

        const std::size_t      end     = body.find('\n');
        const std::string_view current = body.substr(0, end);

        body = end == std::string_view::npos ? std::string_view { } : body.substr(end + 1);

        const std::string_view directive = current.substr(std::min(current.find_first_not_of(" \t"), current.size()));

        if (directive.starts_with("#extension") && directive.contains("GL_GOOGLE_include_directive"))
        {
            shader.text += '\n';
            continue;
        }

        if (!directive.starts_with("#include"))
        {
            shader.text += current;
            shader.text += '\n';
            continue;
        }

        const std::size_t open  = directive.find('"');
        const std::size_t close = open == std::string_view::npos ? open : directive.find('"', open + 1);

        if (close == std::string_view::npos || close == open + 1)
        {
            throw std::runtime_error(std::format("Shader '{}' has an #include without a \"file\" on line {}", core::utf8::to_string(source.path()), line));
        }

        const std::string_view name = directive.substr(open + 1, close - open - 1);
        const TextFile         file { source.path().parent_path() / core::utf8::to_path(name) };

        if (file.content().contains("#include"))
        {
            throw std::runtime_error(std::format("'{}', included by shader '{}', includes another file, which isn't supported", core::utf8::to_string(file.path()), core::utf8::to_string(source.path())));
        }

        shader.included.emplace_back(name);

        shader.text += std::format("#line 1 {}\n{}\n#line {} 0\n", shader.included.size(), file.content(), line + 1);
    }

    return shader;
}

graphics::opengl::GLuint ShaderStage::create(const OpenGLFunctions& opengl, const graphics::opengl::shader_stage_type type)
{
    return opengl.create_shader(std::to_underlying(type));
}

void ShaderStage::destroy(const OpenGLFunctions& opengl, const graphics::opengl::GLuint id)
{
    opengl.delete_shader(id);
}
