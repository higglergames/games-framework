#pragma once

#include "mathematics/mat4.hpp"
#include "opengl_functions.hpp"
#include "opengl_object.hpp"
#include "shader_stage.hpp"

// A linked vertex and fragment shader pair. Throws with the linker's log if linking fails.
class ShaderProgram : public OpenGLObject<ShaderProgram>
{
public:
    ShaderProgram(const OpenGLFunctions& opengl, const ShaderStage& vertex_stage, const ShaderStage& fragment_stage);

    void use() const;

    // Sets a mat4 uniform. Does nothing if the shaders have no uniform with this name, or don't use it.
    void set_uniform(const char* name, const math::mat4& matrix) const;

private:
    friend class OpenGLObject<ShaderProgram>;

    [[nodiscard]] static GLuint create(const OpenGLFunctions& opengl);
    static void                 destroy(const OpenGLFunctions& opengl, GLuint id);
};
