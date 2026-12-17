#pragma once

#include "opengl_functions.hpp"
#include "opengl_object.hpp"

#include "graphics/opengl/buffer_enums.hpp"

// An OpenGL buffer filled with data on creation, used for vertices, indices or uniforms.
class Buffer : public OpenGLObject<Buffer>
{
public:
    Buffer(const OpenGLFunctions& opengl, std::span<const std::byte> data, graphics::opengl::buffer_storage storage);

    // Replaces data.size() bytes from offset. The buffer must have been created with buffer_storage::dynamic.
    void update(std::span<const std::byte> data, graphics::opengl::GLintptr offset) const;

private:
    friend class OpenGLObject<Buffer>;

    [[nodiscard]] static graphics::opengl::GLuint create(const OpenGLFunctions& opengl);
    static void                 destroy(const OpenGLFunctions& opengl, graphics::opengl::GLuint id);
};
