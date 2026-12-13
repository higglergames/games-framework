#pragma once

#include "opengl_functions.hpp"
#include "opengl_object.hpp"
#include "shader_stage.hpp"

// A linked vertex and fragment shader pair. Throws with the linker's log if linking fails.
class ShaderProgram : public OpenGLObject<ShaderProgram>
{
public:
    ShaderProgram(const OpenGLFunctions& opengl, const ShaderStage& vertex_stage, const ShaderStage& fragment_stage);

    void use() const;

private:
    friend class OpenGLObject<ShaderProgram>;

    [[nodiscard]] static graphics::opengl::GLuint create(const OpenGLFunctions& opengl);
    static void                 destroy(const OpenGLFunctions& opengl, graphics::opengl::GLuint id);
};
