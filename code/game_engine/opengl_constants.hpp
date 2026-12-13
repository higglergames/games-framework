#pragma once

// OpenGL's types and constants, as the specification defines them, in place of the Windows SDK's GL/gl.h, which
// stops at OpenGL 1.1 and has no glext.h. Only the ones the framework uses are here.

using GLenum     = unsigned int;
using GLbitfield = unsigned int;
using GLboolean  = unsigned char;
using GLubyte    = unsigned char;
using GLchar     = char;
using GLint      = int;
using GLsizei    = int;
using GLuint     = unsigned int;
using GLfloat    = float;
using GLclampf   = float;
using GLsizeiptr = std::ptrdiff_t;
using GLintptr   = std::ptrdiff_t;

constexpr GLboolean GL_FALSE = 0;
constexpr GLboolean GL_TRUE  = 1;

// For glClear.
constexpr GLbitfield GL_DEPTH_BUFFER_BIT   = 0x00000100;
constexpr GLbitfield GL_STENCIL_BUFFER_BIT = 0x00000400;
constexpr GLbitfield GL_COLOR_BUFFER_BIT   = 0x00004000;

// OpenGL 1.1.
constexpr GLenum GL_NONE                   = 0x0000;
constexpr GLenum GL_LINES                  = 0x0001;
constexpr GLenum GL_TRIANGLES              = 0x0004;
constexpr GLenum GL_LEQUAL                 = 0x0203;
constexpr GLenum GL_SRC_ALPHA              = 0x0302;
constexpr GLenum GL_ONE_MINUS_SRC_ALPHA    = 0x0303;
constexpr GLenum GL_CULL_FACE              = 0x0B44;
constexpr GLenum GL_DEPTH_TEST             = 0x0B71;
constexpr GLenum GL_BLEND                  = 0x0BE2;
constexpr GLenum GL_UNPACK_ALIGNMENT       = 0x0CF5;
constexpr GLenum GL_TEXTURE_2D             = 0x0DE1;
constexpr GLenum GL_DONT_CARE              = 0x1100;
constexpr GLenum GL_UNSIGNED_BYTE          = 0x1401;
constexpr GLenum GL_UNSIGNED_INT           = 0x1405;
constexpr GLenum GL_FLOAT                  = 0x1406;
constexpr GLenum GL_RED                    = 0x1903;
constexpr GLenum GL_RGB                    = 0x1907;
constexpr GLenum GL_RGBA                   = 0x1908;
constexpr GLenum GL_RENDERER               = 0x1F01;
constexpr GLenum GL_VERSION                = 0x1F02;
constexpr GLenum GL_NEAREST                = 0x2600;
constexpr GLenum GL_LINEAR                 = 0x2601;
constexpr GLenum GL_NEAREST_MIPMAP_NEAREST = 0x2700;
constexpr GLenum GL_LINEAR_MIPMAP_LINEAR   = 0x2703;
constexpr GLenum GL_TEXTURE_MAG_FILTER     = 0x2800;
constexpr GLenum GL_TEXTURE_MIN_FILTER     = 0x2801;
constexpr GLenum GL_TEXTURE_WRAP_S         = 0x2802;
constexpr GLenum GL_TEXTURE_WRAP_T         = 0x2803;
constexpr GLenum GL_REPEAT                 = 0x2901;
constexpr GLenum GL_RGB8                   = 0x8051;
constexpr GLenum GL_RGBA8                  = 0x8058;

// Above OpenGL 1.1.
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
