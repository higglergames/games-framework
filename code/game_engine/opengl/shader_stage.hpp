#pragma once

#include "opengl_functions.hpp"
#include "opengl_object.hpp"
#include "files/text_file.hpp"

// TODO move this inside the graphics module
enum class ShaderStageType : graphics::opengl::GLenum
{
    Vertex   = graphics::opengl::GL_VERTEX_SHADER,
    Fragment = graphics::opengl::GL_FRAGMENT_SHADER
};

// A compiled shader stage. Throws with the compiler's log if the source does not compile. The binding points and
// texture units of ShaderBindings are defined after the source's #version line, for its layout(binding = ...).
//
// A line #include "file" is replaced with that file, from the shader's folder, such as the uniform blocks several
// shaders share. The shader says so with #extension GL_GOOGLE_include_directive : require, which is left out here,
// since drivers don't know it: the same source then compiles to SPIR-V with glslangValidator, which reads the
// lines itself. An included file can't include another.
class ShaderStage : public OpenGLObject<ShaderStage>
{
public:
    ShaderStage(const OpenGLFunctions& opengl, ShaderStageType type, const TextFile& source);

private:
    friend class OpenGLObject<ShaderStage>;

    // The source as the driver gets it, and the files it included, in order. The compiler's log numbers the
    // shader's lines as source 0 and each included file's as 1, 2 and so on.
    struct assembled
    {
        std::string              text;
        std::vector<std::string> included;
    };

    // Throws if there is no #version line, or an #include can't be read.
    [[nodiscard]] static assembled assemble(const TextFile& source);

    [[nodiscard]] static graphics::opengl::GLuint create(const OpenGLFunctions& opengl, ShaderStageType type);
    static void                 destroy(const OpenGLFunctions& opengl, graphics::opengl::GLuint id);
};
