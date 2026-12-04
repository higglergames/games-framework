#pragma once

#include "matrix4.hpp"
#include "opengl_functions.hpp"
#include "shader.hpp"

// A linked vertex and fragment shader pair. Throws with the linker's log if linking fails.
class ShaderProgram
{
public:
    ShaderProgram(const OpenGLFunctions& opengl, const Shader& vertex_shader, const Shader& fragment_shader);
    ~ShaderProgram();

    ShaderProgram(const ShaderProgram&)            = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;

    void use() const;

    // Sets a mat4 uniform. Does nothing if the shaders have no uniform with this name, or don't use it.
    void set_uniform(const char* name, const Matrix4& matrix) const;

private:
    const OpenGLFunctions& m_opengl;
    GLuint                 m_id = 0;
};
