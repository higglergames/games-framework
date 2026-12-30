#include "shader_program.hpp"

#include "shader_source.hpp"

#include "core/utf8.hpp"

namespace
{
    template <graphics::opengl::shader_stage_type T>
    void compile(const ShaderStage<T>& shader, const std::filesystem::path& path)
    {
        const ShaderSource source { TextFile { path } };

        try
        {
            shader.compile(source.text());
        }
        catch (const std::exception& exception)
        {
            throw std::runtime_error(std::format("Failed to compile shader '{}':\n{}{}", core::utf8::to_string(path), exception.what(), source.numbering()));
        }
    }
}

ShaderProgram::ShaderProgram(const OpenGLFunctions& opengl)
    : m_opengl(opengl)
{
}

void ShaderProgram::link(const std::filesystem::path& vertex_path, const std::filesystem::path& fragment_path) const
{
    ShaderStage<graphics::opengl::shader_stage_type::vertex>   vertex_shader   { m_opengl };
    ShaderStage<graphics::opengl::shader_stage_type::fragment> fragment_shader { m_opengl };

    const auto destroy_shaders = [&]
    {
        fragment_shader.destroy();
        vertex_shader.destroy();
    };

    // The shaders must be destroyed also when one of them has a mistake.
    try
    {
        vertex_shader.create();
        compile(vertex_shader, vertex_path);

        fragment_shader.create();
        compile(fragment_shader, fragment_path);

        link(vertex_shader, fragment_shader);
    }
    catch (...)
    {
        destroy_shaders();
        throw;
    }

    destroy_shaders();
}

void ShaderProgram::use() const
{
    m_opengl.use_program(_handle);
}

void ShaderProgram::link(const ShaderStage<graphics::opengl::shader_stage_type::vertex>& vertex_shader, const ShaderStage<graphics::opengl::shader_stage_type::fragment>& fragment_shader) const
{
    assert(_handle != 0);

    m_opengl.attach_shader(_handle, vertex_shader.handle());
    m_opengl.attach_shader(_handle, fragment_shader.handle());
    m_opengl.link_program(_handle);

    // The linked program keeps its own copy, so the shaders can be detached and deleted on their own.
    m_opengl.detach_shader(_handle, vertex_shader.handle());
    m_opengl.detach_shader(_handle, fragment_shader.handle());

    graphics::opengl::GLint linked = graphics::opengl::GL_FALSE;
    m_opengl.get_program_iv(_handle, graphics::opengl::GL_LINK_STATUS, &linked);

    if (linked == graphics::opengl::GL_FALSE)
    {
        auto log_length = 0;
        m_opengl.get_program_iv(_handle, graphics::opengl::GL_INFO_LOG_LENGTH, &log_length);

        std::string log(static_cast<std::size_t>(log_length), '\0');
        m_opengl.get_program_info_log(_handle, log_length, nullptr, log.data());

        throw std::runtime_error(std::format("Failed to link shader program:\n{}", log.c_str()));
    }
}
