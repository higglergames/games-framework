#pragma once

#include "opengl_functions.hpp"
#include "text_file.hpp"

enum class ShaderType : GLenum
{
    Vertex   = GL_VERTEX_SHADER,
    Fragment = GL_FRAGMENT_SHADER
};

// A compiled shader stage. Throws with the compiler's log if the source does not compile.
class Shader
{
public:
    Shader(const OpenGLFunctions& opengl, ShaderType type, const TextFile& source);
    ~Shader();

    Shader(const Shader&)            = delete;
    Shader& operator=(const Shader&) = delete;

    [[nodiscard]] GLuint id() const;

private:
    const OpenGLFunctions& m_opengl;
    GLuint                 m_id = 0;
};
