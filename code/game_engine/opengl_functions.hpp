#pragma once

#include "graphics/opengl/constants.hpp"

#include <windows.h>

// The OpenGL 1.1 functions the framework uses, which opengl32.dll exports, so they are called directly.
extern "C"
{
    WINGDIAPI void           APIENTRY glBlendFunc(graphics::opengl::GLenum source_factor, graphics::opengl::GLenum destination_factor);
    WINGDIAPI void           APIENTRY glClear(graphics::opengl::GLbitfield mask);
    WINGDIAPI void           APIENTRY glClearColor(graphics::opengl::GLclampf red, graphics::opengl::GLclampf green, graphics::opengl::GLclampf blue, graphics::opengl::GLclampf alpha);
    WINGDIAPI void           APIENTRY glDeleteTextures(graphics::opengl::GLsizei count, const graphics::opengl::GLuint* textures);
    WINGDIAPI void           APIENTRY glDisable(graphics::opengl::GLenum capability);
    WINGDIAPI void           APIENTRY glDrawArrays(graphics::opengl::GLenum mode, graphics::opengl::GLint first, graphics::opengl::GLsizei count);
    WINGDIAPI void           APIENTRY glDrawElements(graphics::opengl::GLenum mode, graphics::opengl::GLsizei count, graphics::opengl::GLenum type, const void* indices);
    WINGDIAPI void           APIENTRY glEnable(graphics::opengl::GLenum capability);
    WINGDIAPI void           APIENTRY glGetIntegerv(graphics::opengl::GLenum name, graphics::opengl::GLint* values);
    WINGDIAPI const graphics::opengl::GLubyte* APIENTRY glGetString(graphics::opengl::GLenum name);
    WINGDIAPI void           APIENTRY glPixelStorei(graphics::opengl::GLenum name, graphics::opengl::GLint value);
    WINGDIAPI void           APIENTRY glViewport(graphics::opengl::GLint x, graphics::opengl::GLint y, graphics::opengl::GLsizei width, graphics::opengl::GLsizei height);
}

// The callback the driver calls with each debug message (KHR_debug, core in OpenGL 4.3).
using GLDEBUGPROC = void (APIENTRY *)(graphics::opengl::GLenum source, graphics::opengl::GLenum type, graphics::opengl::GLuint id, graphics::opengl::GLenum severity, graphics::opengl::GLsizei length, const graphics::opengl::GLchar* message, const void* user_parameter);

// The OpenGL functions above 1.1 that the framework uses. opengl32.dll only exports OpenGL 1.1,
// so these are loaded from the driver. An OpenGL context must be current when this is created.
class OpenGLFunctions
{
public:
    OpenGLFunctions();

    graphics::opengl::GLuint (APIENTRY *create_shader)(graphics::opengl::GLenum type);
    void   (APIENTRY *shader_source)(graphics::opengl::GLuint shader, graphics::opengl::GLsizei count, const graphics::opengl::GLchar* const* sources, const graphics::opengl::GLint* lengths);
    void   (APIENTRY *compile_shader)(graphics::opengl::GLuint shader);
    void   (APIENTRY *get_shader_iv)(graphics::opengl::GLuint shader, graphics::opengl::GLenum name, graphics::opengl::GLint* parameters);
    void   (APIENTRY *get_shader_info_log)(graphics::opengl::GLuint shader, graphics::opengl::GLsizei size, graphics::opengl::GLsizei* length, graphics::opengl::GLchar* log);
    void   (APIENTRY *delete_shader)(graphics::opengl::GLuint shader);

    graphics::opengl::GLuint (APIENTRY *create_program)();
    void   (APIENTRY *attach_shader)(graphics::opengl::GLuint program, graphics::opengl::GLuint shader);
    void   (APIENTRY *detach_shader)(graphics::opengl::GLuint program, graphics::opengl::GLuint shader);
    void   (APIENTRY *link_program)(graphics::opengl::GLuint program);
    void   (APIENTRY *get_program_iv)(graphics::opengl::GLuint program, graphics::opengl::GLenum name, graphics::opengl::GLint* parameters);
    void   (APIENTRY *get_program_info_log)(graphics::opengl::GLuint program, graphics::opengl::GLsizei size, graphics::opengl::GLsizei* length, graphics::opengl::GLchar* log);
    void   (APIENTRY *use_program)(graphics::opengl::GLuint program);
    void   (APIENTRY *delete_program)(graphics::opengl::GLuint program);

    void   (APIENTRY *create_buffers)(graphics::opengl::GLsizei count, graphics::opengl::GLuint* buffers);
    void   (APIENTRY *named_buffer_storage)(graphics::opengl::GLuint buffer, graphics::opengl::GLsizeiptr size, const void* data, graphics::opengl::GLbitfield flags);
    void   (APIENTRY *named_buffer_sub_data)(graphics::opengl::GLuint buffer, graphics::opengl::GLintptr offset, graphics::opengl::GLsizeiptr size, const void* data);
    void   (APIENTRY *bind_buffer_base)(graphics::opengl::GLenum target, graphics::opengl::GLuint index, graphics::opengl::GLuint buffer);
    void   (APIENTRY *delete_buffers)(graphics::opengl::GLsizei count, const graphics::opengl::GLuint* buffers);

    void   (APIENTRY *create_vertex_arrays)(graphics::opengl::GLsizei count, graphics::opengl::GLuint* vertex_arrays);
    void   (APIENTRY *bind_vertex_array)(graphics::opengl::GLuint vertex_array);
    void   (APIENTRY *vertex_array_vertex_buffer)(graphics::opengl::GLuint vertex_array, graphics::opengl::GLuint binding, graphics::opengl::GLuint buffer, graphics::opengl::GLintptr offset, graphics::opengl::GLsizei stride);
    void   (APIENTRY *vertex_array_element_buffer)(graphics::opengl::GLuint vertex_array, graphics::opengl::GLuint buffer);
    void   (APIENTRY *enable_vertex_array_attrib)(graphics::opengl::GLuint vertex_array, graphics::opengl::GLuint attribute);
    void   (APIENTRY *vertex_array_attrib_format)(graphics::opengl::GLuint vertex_array, graphics::opengl::GLuint attribute, graphics::opengl::GLint size, graphics::opengl::GLenum type, graphics::opengl::GLboolean normalized, graphics::opengl::GLuint relative_offset);
    void   (APIENTRY *vertex_array_attrib_binding)(graphics::opengl::GLuint vertex_array, graphics::opengl::GLuint attribute, graphics::opengl::GLuint binding);
    void   (APIENTRY *delete_vertex_arrays)(graphics::opengl::GLsizei count, const graphics::opengl::GLuint* vertex_arrays);

    void   (APIENTRY *create_textures)(graphics::opengl::GLenum target, graphics::opengl::GLsizei count, graphics::opengl::GLuint* textures);
    void   (APIENTRY *texture_storage_2d)(graphics::opengl::GLuint texture, graphics::opengl::GLsizei levels, graphics::opengl::GLenum internal_format, graphics::opengl::GLsizei width, graphics::opengl::GLsizei height);
    void   (APIENTRY *texture_sub_image_2d)(graphics::opengl::GLuint texture, graphics::opengl::GLint level, graphics::opengl::GLint x, graphics::opengl::GLint y, graphics::opengl::GLsizei width, graphics::opengl::GLsizei height, graphics::opengl::GLenum format, graphics::opengl::GLenum type, const void* pixels);
    void   (APIENTRY *generate_texture_mipmap)(graphics::opengl::GLuint texture);
    void   (APIENTRY *bind_texture_unit)(graphics::opengl::GLuint unit, graphics::opengl::GLuint texture);

    void   (APIENTRY *create_samplers)(graphics::opengl::GLsizei count, graphics::opengl::GLuint* samplers);
    void   (APIENTRY *sampler_parameter_i)(graphics::opengl::GLuint sampler, graphics::opengl::GLenum name, graphics::opengl::GLint value);
    void   (APIENTRY *bind_sampler)(graphics::opengl::GLuint unit, graphics::opengl::GLuint sampler);
    void   (APIENTRY *delete_samplers)(graphics::opengl::GLsizei count, const graphics::opengl::GLuint* samplers);

    void   (APIENTRY *create_renderbuffers)(graphics::opengl::GLsizei count, graphics::opengl::GLuint* renderbuffers);
    void   (APIENTRY *named_renderbuffer_storage_multisample)(graphics::opengl::GLuint renderbuffer, graphics::opengl::GLsizei samples, graphics::opengl::GLenum internal_format, graphics::opengl::GLsizei width, graphics::opengl::GLsizei height);
    void   (APIENTRY *delete_renderbuffers)(graphics::opengl::GLsizei count, const graphics::opengl::GLuint* renderbuffers);

    void   (APIENTRY *create_framebuffers)(graphics::opengl::GLsizei count, graphics::opengl::GLuint* framebuffers);
    void   (APIENTRY *named_framebuffer_texture)(graphics::opengl::GLuint framebuffer, graphics::opengl::GLenum attachment, graphics::opengl::GLuint texture, graphics::opengl::GLint level);
    void   (APIENTRY *named_framebuffer_renderbuffer)(graphics::opengl::GLuint framebuffer, graphics::opengl::GLenum attachment, graphics::opengl::GLenum renderbuffer_target, graphics::opengl::GLuint renderbuffer);
    void   (APIENTRY *named_framebuffer_draw_buffers)(graphics::opengl::GLuint framebuffer, graphics::opengl::GLsizei count, const graphics::opengl::GLenum* buffers);
    void   (APIENTRY *named_framebuffer_read_buffer)(graphics::opengl::GLuint framebuffer, graphics::opengl::GLenum buffer);
    graphics::opengl::GLenum (APIENTRY *check_named_framebuffer_status)(graphics::opengl::GLuint framebuffer, graphics::opengl::GLenum target);
    void   (APIENTRY *bind_framebuffer)(graphics::opengl::GLenum target, graphics::opengl::GLuint framebuffer);
    void   (APIENTRY *get_named_framebuffer_parameter_iv)(graphics::opengl::GLuint framebuffer, graphics::opengl::GLenum name, graphics::opengl::GLint* value);
    void   (APIENTRY *blit_named_framebuffer)(graphics::opengl::GLuint read_framebuffer, graphics::opengl::GLuint draw_framebuffer, graphics::opengl::GLint source_x0, graphics::opengl::GLint source_y0, graphics::opengl::GLint source_x1, graphics::opengl::GLint source_y1, graphics::opengl::GLint target_x0, graphics::opengl::GLint target_y0, graphics::opengl::GLint target_x1, graphics::opengl::GLint target_y1, graphics::opengl::GLbitfield mask, graphics::opengl::GLenum filter);
    void   (APIENTRY *delete_framebuffers)(graphics::opengl::GLsizei count, const graphics::opengl::GLuint* framebuffers);

    void   (APIENTRY *debug_message_callback)(GLDEBUGPROC callback, const void* user_parameter);
    void   (APIENTRY *debug_message_control)(graphics::opengl::GLenum source, graphics::opengl::GLenum type, graphics::opengl::GLenum severity, graphics::opengl::GLsizei count, const graphics::opengl::GLuint* ids, graphics::opengl::GLboolean enabled);
};
