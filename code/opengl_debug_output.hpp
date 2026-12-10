#pragma once

#include "opengl_functions.hpp"

// Reports OpenGL mistakes as they happen, through the driver's debug message callback (KHR_debug, core in
// OpenGL 4.3), in place of glGetError checks after each call.
//
// It only does anything on a debug context, which WindowManager creates in Debug builds. The messages are
// synchronous, so the callback runs inside the call that caused it: with a debugger attached, errors break
// there, and the call stack shows the line at fault.
class OpenGLDebugOutput
{
public:
    explicit OpenGLDebugOutput(const OpenGLFunctions& opengl);
    ~OpenGLDebugOutput();

    // The callback is installed once per context, so a copy would remove it twice.
    OpenGLDebugOutput(const OpenGLDebugOutput&)            = delete;
    OpenGLDebugOutput& operator=(const OpenGLDebugOutput&) = delete;

    // Whether the context is a debug context, so messages are reported.
    [[nodiscard]] bool enabled() const;

private:
    static void APIENTRY on_message(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* user_parameter);

    [[nodiscard]] static std::string_view source_name(GLenum source);
    [[nodiscard]] static std::string_view type_name(GLenum type);
    [[nodiscard]] static std::string_view severity_name(GLenum severity);

    const OpenGLFunctions& m_opengl;
    bool                   m_enabled { };
};
