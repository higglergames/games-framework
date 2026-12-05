#pragma once

#include "opengl_functions.hpp"
#include "opengl_object.hpp"
#include "text_file.hpp"

enum class ShaderType : GLenum
{
    Vertex   = GL_VERTEX_SHADER,
    Fragment = GL_FRAGMENT_SHADER
};

// A compiled shader stage. Throws with the compiler's log if the source does not compile.
class Shader : public OpenGLObject<Shader>
{
public:
    Shader(const OpenGLFunctions& opengl, ShaderType type, const TextFile& source);

private:
    friend class OpenGLObject<Shader>;

    [[nodiscard]] static GLuint create(const OpenGLFunctions& opengl, ShaderType type);
    static void                 destroy(const OpenGLFunctions& opengl, GLuint id);
};
