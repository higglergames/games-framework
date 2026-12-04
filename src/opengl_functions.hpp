#pragma once

#include <windows.h>
#include <GL/gl.h>

// OpenGL types and constants above 1.1 (the Windows SDK has no glext.h).
using GLchar = char;

constexpr GLenum GL_FRAGMENT_SHADER  = 0x8B30;
constexpr GLenum GL_VERTEX_SHADER    = 0x8B31;
constexpr GLenum GL_COMPILE_STATUS   = 0x8B81;
constexpr GLenum GL_LINK_STATUS      = 0x8B82;
constexpr GLenum GL_INFO_LOG_LENGTH  = 0x8B84;

// The OpenGL functions above 1.1 that the framework uses. opengl32.dll only exports OpenGL 1.1,
// so these are loaded from the driver. An OpenGL context must be current when this is created.
class OpenGLFunctions
{
public:
    OpenGLFunctions();

    GLuint (APIENTRY *create_shader)(GLenum type)                                                                     = nullptr;
    void   (APIENTRY *shader_source)(GLuint shader, GLsizei count, const GLchar* const* sources, const GLint* lengths) = nullptr;
    void   (APIENTRY *compile_shader)(GLuint shader)                                                                  = nullptr;
    void   (APIENTRY *get_shader_iv)(GLuint shader, GLenum name, GLint* parameters)                                   = nullptr;
    void   (APIENTRY *get_shader_info_log)(GLuint shader, GLsizei size, GLsizei* length, GLchar* log)                 = nullptr;
    void   (APIENTRY *delete_shader)(GLuint shader)                                                                   = nullptr;

    GLuint (APIENTRY *create_program)()                                                                               = nullptr;
    void   (APIENTRY *attach_shader)(GLuint program, GLuint shader)                                                   = nullptr;
    void   (APIENTRY *detach_shader)(GLuint program, GLuint shader)                                                   = nullptr;
    void   (APIENTRY *link_program)(GLuint program)                                                                   = nullptr;
    void   (APIENTRY *get_program_iv)(GLuint program, GLenum name, GLint* parameters)                                 = nullptr;
    void   (APIENTRY *get_program_info_log)(GLuint program, GLsizei size, GLsizei* length, GLchar* log)               = nullptr;
    void   (APIENTRY *use_program)(GLuint program)                                                                    = nullptr;
    void   (APIENTRY *delete_program)(GLuint program)                                                                 = nullptr;
};
