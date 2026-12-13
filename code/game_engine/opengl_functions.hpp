#pragma once

#include "opengl_constants.hpp"

#include <windows.h>

// The OpenGL 1.1 functions the framework uses, which opengl32.dll exports, so they are called directly.
extern "C"
{
    WINGDIAPI void           APIENTRY glBlendFunc(GLenum source_factor, GLenum destination_factor);
    WINGDIAPI void           APIENTRY glClear(GLbitfield mask);
    WINGDIAPI void           APIENTRY glClearColor(GLclampf red, GLclampf green, GLclampf blue, GLclampf alpha);
    WINGDIAPI void           APIENTRY glDeleteTextures(GLsizei count, const GLuint* textures);
    WINGDIAPI void           APIENTRY glDisable(GLenum capability);
    WINGDIAPI void           APIENTRY glDrawArrays(GLenum mode, GLint first, GLsizei count);
    WINGDIAPI void           APIENTRY glDrawElements(GLenum mode, GLsizei count, GLenum type, const void* indices);
    WINGDIAPI void           APIENTRY glEnable(GLenum capability);
    WINGDIAPI void           APIENTRY glGetIntegerv(GLenum name, GLint* values);
    WINGDIAPI const GLubyte* APIENTRY glGetString(GLenum name);
    WINGDIAPI void           APIENTRY glPixelStorei(GLenum name, GLint value);
    WINGDIAPI void           APIENTRY glViewport(GLint x, GLint y, GLsizei width, GLsizei height);
}

// The callback the driver calls with each debug message (KHR_debug, core in OpenGL 4.3).
using GLDEBUGPROC = void (APIENTRY *)(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* user_parameter);

// The OpenGL functions above 1.1 that the framework uses. opengl32.dll only exports OpenGL 1.1,
// so these are loaded from the driver. An OpenGL context must be current when this is created.
class OpenGLFunctions
{
public:
    OpenGLFunctions();

    GLuint (APIENTRY *create_shader)(GLenum type);
    void   (APIENTRY *shader_source)(GLuint shader, GLsizei count, const GLchar* const* sources, const GLint* lengths);
    void   (APIENTRY *compile_shader)(GLuint shader);
    void   (APIENTRY *get_shader_iv)(GLuint shader, GLenum name, GLint* parameters);
    void   (APIENTRY *get_shader_info_log)(GLuint shader, GLsizei size, GLsizei* length, GLchar* log);
    void   (APIENTRY *delete_shader)(GLuint shader);

    GLuint (APIENTRY *create_program)();
    void   (APIENTRY *attach_shader)(GLuint program, GLuint shader);
    void   (APIENTRY *detach_shader)(GLuint program, GLuint shader);
    void   (APIENTRY *link_program)(GLuint program);
    void   (APIENTRY *get_program_iv)(GLuint program, GLenum name, GLint* parameters);
    void   (APIENTRY *get_program_info_log)(GLuint program, GLsizei size, GLsizei* length, GLchar* log);
    void   (APIENTRY *use_program)(GLuint program);
    void   (APIENTRY *delete_program)(GLuint program);

    void   (APIENTRY *create_buffers)(GLsizei count, GLuint* buffers);
    void   (APIENTRY *named_buffer_storage)(GLuint buffer, GLsizeiptr size, const void* data, GLbitfield flags);
    void   (APIENTRY *named_buffer_sub_data)(GLuint buffer, GLintptr offset, GLsizeiptr size, const void* data);
    void   (APIENTRY *bind_buffer_base)(GLenum target, GLuint index, GLuint buffer);
    void   (APIENTRY *delete_buffers)(GLsizei count, const GLuint* buffers);

    void   (APIENTRY *create_vertex_arrays)(GLsizei count, GLuint* vertex_arrays);
    void   (APIENTRY *bind_vertex_array)(GLuint vertex_array);
    void   (APIENTRY *vertex_array_vertex_buffer)(GLuint vertex_array, GLuint binding, GLuint buffer, GLintptr offset, GLsizei stride);
    void   (APIENTRY *vertex_array_element_buffer)(GLuint vertex_array, GLuint buffer);
    void   (APIENTRY *enable_vertex_array_attrib)(GLuint vertex_array, GLuint attribute);
    void   (APIENTRY *vertex_array_attrib_format)(GLuint vertex_array, GLuint attribute, GLint size, GLenum type, GLboolean normalized, GLuint relative_offset);
    void   (APIENTRY *vertex_array_attrib_binding)(GLuint vertex_array, GLuint attribute, GLuint binding);
    void   (APIENTRY *delete_vertex_arrays)(GLsizei count, const GLuint* vertex_arrays);

    void   (APIENTRY *create_textures)(GLenum target, GLsizei count, GLuint* textures);
    void   (APIENTRY *texture_storage_2d)(GLuint texture, GLsizei levels, GLenum internal_format, GLsizei width, GLsizei height);
    void   (APIENTRY *texture_sub_image_2d)(GLuint texture, GLint level, GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, const void* pixels);
    void   (APIENTRY *generate_texture_mipmap)(GLuint texture);
    void   (APIENTRY *bind_texture_unit)(GLuint unit, GLuint texture);

    void   (APIENTRY *create_samplers)(GLsizei count, GLuint* samplers);
    void   (APIENTRY *sampler_parameter_i)(GLuint sampler, GLenum name, GLint value);
    void   (APIENTRY *bind_sampler)(GLuint unit, GLuint sampler);
    void   (APIENTRY *delete_samplers)(GLsizei count, const GLuint* samplers);

    void   (APIENTRY *create_renderbuffers)(GLsizei count, GLuint* renderbuffers);
    void   (APIENTRY *named_renderbuffer_storage_multisample)(GLuint renderbuffer, GLsizei samples, GLenum internal_format, GLsizei width, GLsizei height);
    void   (APIENTRY *delete_renderbuffers)(GLsizei count, const GLuint* renderbuffers);

    void   (APIENTRY *create_framebuffers)(GLsizei count, GLuint* framebuffers);
    void   (APIENTRY *named_framebuffer_texture)(GLuint framebuffer, GLenum attachment, GLuint texture, GLint level);
    void   (APIENTRY *named_framebuffer_renderbuffer)(GLuint framebuffer, GLenum attachment, GLenum renderbuffer_target, GLuint renderbuffer);
    void   (APIENTRY *named_framebuffer_draw_buffers)(GLuint framebuffer, GLsizei count, const GLenum* buffers);
    void   (APIENTRY *named_framebuffer_read_buffer)(GLuint framebuffer, GLenum buffer);
    GLenum (APIENTRY *check_named_framebuffer_status)(GLuint framebuffer, GLenum target);
    void   (APIENTRY *bind_framebuffer)(GLenum target, GLuint framebuffer);
    void   (APIENTRY *get_named_framebuffer_parameter_iv)(GLuint framebuffer, GLenum name, GLint* value);
    void   (APIENTRY *blit_named_framebuffer)(GLuint read_framebuffer, GLuint draw_framebuffer, GLint source_x0, GLint source_y0, GLint source_x1, GLint source_y1, GLint target_x0, GLint target_y0, GLint target_x1, GLint target_y1, GLbitfield mask, GLenum filter);
    void   (APIENTRY *delete_framebuffers)(GLsizei count, const GLuint* framebuffers);

    void   (APIENTRY *debug_message_callback)(GLDEBUGPROC callback, const void* user_parameter);
    void   (APIENTRY *debug_message_control)(GLenum source, GLenum type, GLenum severity, GLsizei count, const GLuint* ids, GLboolean enabled);
};
