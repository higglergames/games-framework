#pragma once

#include "opengl_functions.hpp"

#include <cstddef>
#include <span>

// An immutable OpenGL buffer filled with data on creation, used for vertices or indices.
class Buffer
{
public:
    Buffer(const OpenGLFunctions& opengl, std::span<const std::byte> data);
    ~Buffer();

    Buffer(const Buffer&)            = delete;
    Buffer& operator=(const Buffer&) = delete;

    [[nodiscard]] GLuint id() const;

private:
    const OpenGLFunctions& m_opengl;
    GLuint                 m_id = 0;
};
