#include "opengl_debug_output.hpp"

OpenGLDebugOutput::OpenGLDebugOutput(const OpenGLFunctions& opengl)
    : m_opengl(opengl)
{
    GLint context_flags = 0;
    glGetIntegerv(GL_CONTEXT_FLAGS, &context_flags);

    m_enabled = (context_flags & GL_CONTEXT_FLAG_DEBUG_BIT) != 0;

    if (!m_enabled)
    {
        return;
    }

    // Synchronous, so the callback runs on this thread inside the call at fault, rather than later on a driver thread.
    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);

    m_opengl.debug_message_callback(&on_message, nullptr);

    // Notifications are the driver describing what it did, such as where it put a buffer, not mistakes.
    m_opengl.debug_message_control(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);

    std::println("OpenGL debug output is on");
}

OpenGLDebugOutput::~OpenGLDebugOutput()
{
    if (!m_enabled)
    {
        return;
    }

    m_opengl.debug_message_callback(nullptr, nullptr);
    glDisable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDisable(GL_DEBUG_OUTPUT);
}

bool OpenGLDebugOutput::enabled() const
{
    return m_enabled;
}

void APIENTRY OpenGLDebugOutput::on_message(const GLenum source, const GLenum type, const GLuint id, const GLenum severity, const GLsizei length,
                                            const GLchar* message, const void*)
{
    // The driver calls this from inside a C API, so nothing may be thrown out of it.
    const std::string_view text = length > 0 ? std::string_view { message, static_cast<std::size_t>(length) } : std::string_view { message };

    std::println(stderr, "OpenGL {} {} from {} ({}): {}", severity_name(severity), type_name(type), source_name(source), id, text);

    // Stop at the call that caused an error, while it is still on the call stack.
    if ((type == GL_DEBUG_TYPE_ERROR || severity == GL_DEBUG_SEVERITY_HIGH) && IsDebuggerPresent())
    {
        __debugbreak();
    }
}

std::string_view OpenGLDebugOutput::source_name(const GLenum source)
{
    switch (source)
    {
        case GL_DEBUG_SOURCE_API:             return "the API";
        case GL_DEBUG_SOURCE_WINDOW_SYSTEM:   return "the window system";
        case GL_DEBUG_SOURCE_SHADER_COMPILER: return "the shader compiler";
        case GL_DEBUG_SOURCE_THIRD_PARTY:     return "a third party";
        case GL_DEBUG_SOURCE_APPLICATION:     return "the application";
        default:                              return "another source";
    }
}

std::string_view OpenGLDebugOutput::type_name(const GLenum type)
{
    switch (type)
    {
        case GL_DEBUG_TYPE_ERROR:               return "error";
        case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: return "deprecated behaviour";
        case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:  return "undefined behaviour";
        case GL_DEBUG_TYPE_PORTABILITY:         return "portability issue";
        case GL_DEBUG_TYPE_PERFORMANCE:         return "performance issue";
        case GL_DEBUG_TYPE_MARKER:              return "marker";
        case GL_DEBUG_TYPE_PUSH_GROUP:          return "group push";
        case GL_DEBUG_TYPE_POP_GROUP:           return "group pop";
        default:                                return "message";
    }
}

std::string_view OpenGLDebugOutput::severity_name(const GLenum severity)
{
    switch (severity)
    {
        case GL_DEBUG_SEVERITY_HIGH:         return "high";
        case GL_DEBUG_SEVERITY_MEDIUM:       return "medium";
        case GL_DEBUG_SEVERITY_LOW:          return "low";
        case GL_DEBUG_SEVERITY_NOTIFICATION: return "notification";
        default:                             return "unknown";
    }
}
