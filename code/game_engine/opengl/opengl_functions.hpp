#pragma once

#include "graphics/opengl/constants.hpp"

using GLDEBUGPROC = void (APIENTRY*)(graphics::opengl::GLenum source, graphics::opengl::GLenum type, graphics::opengl::GLuint id, graphics::opengl::GLenum severity, graphics::opengl::GLint length, const graphics::opengl::GLchar* message, const void* user_parameter);

class OpenGLFunctions
{
public:
    OpenGLFunctions();

    // OpenGL 1.1.
    const graphics::opengl::GLubyte* (APIENTRY *get_string)(graphics::opengl::GLenum name);

    void   (APIENTRY *named_framebuffer_texture)(graphics::opengl::GLuint framebuffer, graphics::opengl::GLenum attachment, graphics::opengl::GLuint texture, graphics::opengl::GLint level);
    void   (APIENTRY *named_framebuffer_renderbuffer)(graphics::opengl::GLuint framebuffer, graphics::opengl::GLenum attachment, graphics::opengl::GLenum renderbuffer_target, graphics::opengl::GLuint renderbuffer);
    void   (APIENTRY *named_framebuffer_draw_buffers)(graphics::opengl::GLuint framebuffer, graphics::opengl::GLint count, const graphics::opengl::GLenum* buffers);
    void   (APIENTRY *named_framebuffer_read_buffer)(graphics::opengl::GLuint framebuffer, graphics::opengl::GLenum buffer);
    graphics::opengl::GLenum (APIENTRY *check_named_framebuffer_status)(graphics::opengl::GLuint framebuffer, graphics::opengl::GLenum target);
    void   (APIENTRY *bind_framebuffer)(graphics::opengl::GLenum target, graphics::opengl::GLuint framebuffer);
    void   (APIENTRY *get_named_framebuffer_parameter_iv)(graphics::opengl::GLuint framebuffer, graphics::opengl::GLenum name, graphics::opengl::GLint* value);
    void   (APIENTRY *blit_named_framebuffer)(graphics::opengl::GLuint read_framebuffer, graphics::opengl::GLuint draw_framebuffer, graphics::opengl::GLint source_x0, graphics::opengl::GLint source_y0, graphics::opengl::GLint source_x1, graphics::opengl::GLint source_y1, graphics::opengl::GLint target_x0, graphics::opengl::GLint target_y0, graphics::opengl::GLint target_x1, graphics::opengl::GLint target_y1, graphics::opengl::GLbitfield mask, graphics::opengl::GLenum filter);

    void   (APIENTRY *debug_message_callback)(GLDEBUGPROC callback, const void* user_parameter);
    void   (APIENTRY *debug_message_control)(graphics::opengl::GLenum source, graphics::opengl::GLenum type, graphics::opengl::GLenum severity, graphics::opengl::GLint count, const graphics::opengl::GLuint* ids, graphics::opengl::GLboolean enabled);
};
