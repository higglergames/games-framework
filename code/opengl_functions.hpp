#pragma once

#include <windows.h>
#include <GL/gl.h>

// OpenGL types and constants above 1.1 (the Windows SDK has no glext.h).
using GLchar     = char;
using GLsizeiptr = std::ptrdiff_t;
using GLintptr   = std::ptrdiff_t;

// The callback the driver calls with each debug message (KHR_debug, core in OpenGL 4.3).
using GLDEBUGPROC = void (APIENTRY *)(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* user_parameter);

constexpr GLenum GL_DYNAMIC_STORAGE_BIT                       = 0x0100;
constexpr GLenum GL_SAMPLE_BUFFERS                            = 0x80A8;
constexpr GLenum GL_SAMPLES                                   = 0x80A9;
constexpr GLenum GL_CLAMP_TO_EDGE                             = 0x812F;
constexpr GLenum GL_DEPTH_COMPONENT24                         = 0x81A6;
constexpr GLenum GL_FRAMEBUFFER_UNDEFINED                     = 0x8219;
constexpr GLenum GL_DEPTH_STENCIL_ATTACHMENT                  = 0x821A;
constexpr GLenum GL_CONTEXT_FLAGS                             = 0x821E;
constexpr GLenum GL_R8                                        = 0x8229;
constexpr GLenum GL_DEBUG_OUTPUT_SYNCHRONOUS                  = 0x8242;
constexpr GLenum GL_DEBUG_SOURCE_API                          = 0x8246;
constexpr GLenum GL_DEBUG_SOURCE_WINDOW_SYSTEM                = 0x8247;
constexpr GLenum GL_DEBUG_SOURCE_SHADER_COMPILER              = 0x8248;
constexpr GLenum GL_DEBUG_SOURCE_THIRD_PARTY                  = 0x8249;
constexpr GLenum GL_DEBUG_SOURCE_APPLICATION                  = 0x824A;
constexpr GLenum GL_DEBUG_SOURCE_OTHER                        = 0x824B;
constexpr GLenum GL_DEBUG_TYPE_ERROR                          = 0x824C;
constexpr GLenum GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR            = 0x824D;
constexpr GLenum GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR             = 0x824E;
constexpr GLenum GL_DEBUG_TYPE_PORTABILITY                    = 0x824F;
constexpr GLenum GL_DEBUG_TYPE_PERFORMANCE                    = 0x8250;
constexpr GLenum GL_DEBUG_TYPE_OTHER                          = 0x8251;
constexpr GLenum GL_DEBUG_TYPE_MARKER                         = 0x8268;
constexpr GLenum GL_DEBUG_TYPE_PUSH_GROUP                     = 0x8269;
constexpr GLenum GL_DEBUG_TYPE_POP_GROUP                      = 0x826A;
constexpr GLenum GL_DEBUG_SEVERITY_NOTIFICATION               = 0x826B;
constexpr GLenum GL_MIRRORED_REPEAT                           = 0x8370;
constexpr GLenum GL_RGBA16F                                   = 0x881A;
constexpr GLenum GL_TEXTURE_COMPARE_MODE                      = 0x884C;
constexpr GLenum GL_TEXTURE_COMPARE_FUNC                      = 0x884D;
constexpr GLenum GL_COMPARE_REF_TO_TEXTURE                    = 0x884E;
constexpr GLenum GL_DEPTH24_STENCIL8                          = 0x88F0;
constexpr GLenum GL_UNIFORM_BUFFER                            = 0x8A11;
constexpr GLenum GL_FRAGMENT_SHADER                           = 0x8B30;
constexpr GLenum GL_VERTEX_SHADER                             = 0x8B31;
constexpr GLenum GL_COMPILE_STATUS                            = 0x8B81;
constexpr GLenum GL_LINK_STATUS                               = 0x8B82;
constexpr GLenum GL_INFO_LOG_LENGTH                           = 0x8B84;
constexpr GLenum GL_SRGB8                                     = 0x8C41;
constexpr GLenum GL_SRGB8_ALPHA8                              = 0x8C43;
constexpr GLenum GL_DEPTH_COMPONENT32F                        = 0x8CAC;
constexpr GLenum GL_FRAMEBUFFER_COMPLETE                      = 0x8CD5;
constexpr GLenum GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT         = 0x8CD6;
constexpr GLenum GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT = 0x8CD7;
constexpr GLenum GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER        = 0x8CDB;
constexpr GLenum GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER        = 0x8CDC;
constexpr GLenum GL_FRAMEBUFFER_UNSUPPORTED                   = 0x8CDD;
constexpr GLenum GL_COLOR_ATTACHMENT0                         = 0x8CE0;
constexpr GLenum GL_DEPTH_ATTACHMENT                          = 0x8D00;
constexpr GLenum GL_FRAMEBUFFER                               = 0x8D40;
constexpr GLenum GL_RENDERBUFFER                              = 0x8D41;
constexpr GLenum GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE        = 0x8D56;
constexpr GLenum GL_FRAMEBUFFER_INCOMPLETE_LAYER_TARGETS      = 0x8DA8;
constexpr GLenum GL_FRAMEBUFFER_SRGB                          = 0x8DB9;
constexpr GLenum GL_DEBUG_SEVERITY_HIGH                       = 0x9146;
constexpr GLenum GL_DEBUG_SEVERITY_MEDIUM                     = 0x9147;
constexpr GLenum GL_DEBUG_SEVERITY_LOW                        = 0x9148;
constexpr GLenum GL_DEBUG_OUTPUT                              = 0x92E0;
constexpr GLenum GL_CONTEXT_FLAG_DEBUG_BIT                    = 0x00000002;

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
