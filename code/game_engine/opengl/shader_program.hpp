#pragma once

#include "opengl_functions.hpp"
#include "shader_stage.hpp"

#include "graphics/opengl/shader_program_functions.hpp"

class ShaderProgram final : public graphics::opengl::Object
{
public:
    // The OpenGL functions must outlive it.
    explicit ShaderProgram(const OpenGLFunctions& opengl);

    // Links the two shaders, which must be compiled, after create(). They can be destroyed after. Throws if they don't fit
    // together.
    void link(const ShaderStage<graphics::opengl::shader_stage_type::vertex>& vertex_shader, const ShaderStage<graphics::opengl::shader_stage_type::fragment>& fragment_shader) const;

    // Compiles the two shaders from their files and links them, after create(). Throws if a file can't be read, or a
    // shader has a mistake. The program must still be destroyed then.
    void link(const std::filesystem::path& vertex_path, const std::filesystem::path& fragment_path) const;

    void use() const;

private:
    void create_handle() noexcept override
    {
        _handle = graphics::opengl::glCreateProgram();
    }

    void destroy_handle() const noexcept override
    {
        graphics::opengl::glDeleteProgram(_handle);
    }

    const OpenGLFunctions& m_opengl;
};
