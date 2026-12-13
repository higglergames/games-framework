#pragma once

#include "opengl_functions.hpp"
#include "opengl_object.hpp"

enum class BufferStorage : graphics::opengl::GLbitfield
{
    // The data is set once on creation.
    Static  = 0,

    // The data can be changed later with Buffer::update.
    Dynamic = graphics::opengl::GL_DYNAMIC_STORAGE_BIT
};

// An OpenGL buffer filled with data on creation, used for vertices, indices or uniforms.
class Buffer : public OpenGLObject<Buffer>
{
public:
    Buffer(const OpenGLFunctions& opengl, std::span<const std::byte> data, BufferStorage storage = BufferStorage::Static);

    // Replaces data.size() bytes from offset. The buffer must have been created with BufferStorage::Dynamic.
    void update(std::span<const std::byte> data, graphics::opengl::GLintptr offset = 0) const;

private:
    friend class OpenGLObject<Buffer>;

    [[nodiscard]] static graphics::opengl::GLuint create(const OpenGLFunctions& opengl);
    static void                 destroy(const OpenGLFunctions& opengl, graphics::opengl::GLuint id);
};
