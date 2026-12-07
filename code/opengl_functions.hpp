#pragma once

#include <windows.h>
#include <GL/gl.h>

// OpenGL types and constants above 1.1 (the Windows SDK has no glext.h).
using GLchar     = char;
using GLsizeiptr = std::ptrdiff_t;
using GLintptr   = std::ptrdiff_t;

constexpr GLenum GL_DYNAMIC_STORAGE_BIT = 0x0100;
constexpr GLenum GL_SAMPLES             = 0x80A9;
constexpr GLenum GL_CLAMP_TO_EDGE       = 0x812F;
constexpr GLenum GL_MIRRORED_REPEAT     = 0x8370;
constexpr GLenum GL_UNIFORM_BUFFER      = 0x8A11;
constexpr GLenum GL_FRAGMENT_SHADER     = 0x8B30;
constexpr GLenum GL_VERTEX_SHADER       = 0x8B31;
constexpr GLenum GL_COMPILE_STATUS      = 0x8B81;
constexpr GLenum GL_LINK_STATUS         = 0x8B82;
constexpr GLenum GL_INFO_LOG_LENGTH     = 0x8B84;
constexpr GLenum GL_SRGB8               = 0x8C41;
constexpr GLenum GL_SRGB8_ALPHA8        = 0x8C43;
constexpr GLenum GL_FRAMEBUFFER_SRGB    = 0x8DB9;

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

    GLint  (APIENTRY *get_uniform_location)(GLuint program, const GLchar* name);
    void   (APIENTRY *program_uniform_matrix_4fv)(GLuint program, GLint location, GLsizei count, GLboolean transpose, const GLfloat* values);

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
};
