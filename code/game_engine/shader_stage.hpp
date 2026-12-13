#pragma once

#include "opengl_functions.hpp"
#include "opengl_object.hpp"
#include "text_file.hpp"

enum class ShaderStageType : graphics::opengl::GLenum
{
    Vertex   = graphics::opengl::GL_VERTEX_SHADER,
    Fragment = graphics::opengl::GL_FRAGMENT_SHADER
};

// A compiled shader stage. Throws with the compiler's log if the source does not compile. The binding points and
// texture units of ShaderBindings are defined after the source's #version line, for its layout(binding = ...).
class ShaderStage : public OpenGLObject<ShaderStage>
{
public:
    ShaderStage(const OpenGLFunctions& opengl, ShaderStageType type, const TextFile& source);

private:
    friend class OpenGLObject<ShaderStage>;

    [[nodiscard]] static graphics::opengl::GLuint create(const OpenGLFunctions& opengl, ShaderStageType type);
    static void                 destroy(const OpenGLFunctions& opengl, graphics::opengl::GLuint id);
};
