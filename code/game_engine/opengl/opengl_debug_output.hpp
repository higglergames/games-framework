#pragma once

#include "opengl_functions.hpp"

// Reports OpenGL mistakes as they happen, through the driver's debug message callback (KHR_debug, core in
// OpenGL 4.3), in place of glGetError checks after each call.
//
// It only does anything on a debug context, which WindowManager creates in Debug builds. The messages are
// synchronous, so the callback runs inside the call that caused it. An error stops the program there: a debugger
// shows the line at fault, and without one the program ends, with the message as its last line.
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
    // The driver calls it from inside a C API, which an exception can't pass through, so it never throws.
    static void APIENTRY on_message(graphics::opengl::GLenum source, graphics::opengl::GLenum type, graphics::opengl::GLuint id, graphics::opengl::GLenum severity, graphics::opengl::GLint length, const graphics::opengl::GLchar* message, const void* user_parameter) noexcept;

    [[nodiscard]] static std::string_view source_name(graphics::opengl::GLenum source);
    [[nodiscard]] static std::string_view type_name(graphics::opengl::GLenum type);
    [[nodiscard]] static std::string_view severity_name(graphics::opengl::GLenum severity);

    const OpenGLFunctions& m_opengl;
    bool                   m_enabled { };
};
