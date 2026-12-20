#include "opengl_debug_output.hpp"

#include "graphics/opengl/pipeline_functions.hpp"

OpenGLDebugOutput::OpenGLDebugOutput(const OpenGLFunctions& opengl)
    : m_opengl(opengl)
{
    graphics::opengl::GLint context_flags = 0;
    m_opengl.get_integer_v(graphics::opengl::GL_CONTEXT_FLAGS, &context_flags);

    m_enabled = (context_flags & graphics::opengl::GL_CONTEXT_FLAG_DEBUG_BIT) != 0;

    if (!m_enabled)
    {
        return;
    }

    // Synchronous, so the callback runs on this thread inside the call at fault, rather than later on a driver thread.
    graphics::opengl::glEnable(graphics::opengl::GL_DEBUG_OUTPUT);
    graphics::opengl::glEnable(graphics::opengl::GL_DEBUG_OUTPUT_SYNCHRONOUS);

    m_opengl.debug_message_callback(&on_message, nullptr);

    // Notifications are the driver describing what it did, such as where it put a buffer, not mistakes.
    m_opengl.debug_message_control(graphics::opengl::GL_DONT_CARE, graphics::opengl::GL_DONT_CARE, graphics::opengl::GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, graphics::opengl::GL_FALSE);

    std::println("OpenGL debug output is on");
}

OpenGLDebugOutput::~OpenGLDebugOutput()
{
    if (!m_enabled)
    {
        return;
    }

    m_opengl.debug_message_callback(nullptr, nullptr);

    graphics::opengl::glDisable(graphics::opengl::GL_DEBUG_OUTPUT_SYNCHRONOUS);
    graphics::opengl::glDisable(graphics::opengl::GL_DEBUG_OUTPUT);
}

bool OpenGLDebugOutput::enabled() const
{
    return m_enabled;
}

void APIENTRY OpenGLDebugOutput::on_message(const graphics::opengl::GLenum source, const graphics::opengl::GLenum type, const graphics::opengl::GLuint id, const graphics::opengl::GLenum severity, const graphics::opengl::GLsize length,
                                            const graphics::opengl::GLchar* message, const void*) noexcept
{
    const std::string_view text = length > 0 ? std::string_view { message, static_cast<std::size_t>(length) } : std::string_view { message };

    // Printing can throw, such as when stderr is a pipe that was closed. Then this message is lost, and the app goes
    // on: the driver's C code, which called this, can't let an exception through.
    try
    {
        std::println(stderr, "OpenGL {} {} from {} ({}): {}", severity_name(severity), type_name(type), source_name(source), id, text);
    }
    catch (...)
    {
    }

    // Stop at the call that caused an error, while it is still on the call stack.
    if ((type == graphics::opengl::GL_DEBUG_TYPE_ERROR || severity == graphics::opengl::GL_DEBUG_SEVERITY_HIGH) && IsDebuggerPresent())
    {
        __debugbreak();
    }
}

std::string_view OpenGLDebugOutput::source_name(const graphics::opengl::GLenum source)
{
    switch (source)
    {
        case graphics::opengl::GL_DEBUG_SOURCE_API:             return "the API";
        case graphics::opengl::GL_DEBUG_SOURCE_WINDOW_SYSTEM:   return "the window system";
        case graphics::opengl::GL_DEBUG_SOURCE_SHADER_COMPILER: return "the shader compiler";
        case graphics::opengl::GL_DEBUG_SOURCE_THIRD_PARTY:     return "a third party";
        case graphics::opengl::GL_DEBUG_SOURCE_APPLICATION:     return "the application";
        default:                              return "another source";
    }
}

std::string_view OpenGLDebugOutput::type_name(const graphics::opengl::GLenum type)
{
    switch (type)
    {
        case graphics::opengl::GL_DEBUG_TYPE_ERROR:               return "error";
        case graphics::opengl::GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: return "deprecated behaviour";
        case graphics::opengl::GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:  return "undefined behaviour";
        case graphics::opengl::GL_DEBUG_TYPE_PORTABILITY:         return "portability issue";
        case graphics::opengl::GL_DEBUG_TYPE_PERFORMANCE:         return "performance issue";
        case graphics::opengl::GL_DEBUG_TYPE_MARKER:              return "marker";
        case graphics::opengl::GL_DEBUG_TYPE_PUSH_GROUP:          return "group push";
        case graphics::opengl::GL_DEBUG_TYPE_POP_GROUP:           return "group pop";
        default:                                return "message";
    }
}

std::string_view OpenGLDebugOutput::severity_name(const graphics::opengl::GLenum severity)
{
    switch (severity)
    {
        case graphics::opengl::GL_DEBUG_SEVERITY_HIGH:         return "high";
        case graphics::opengl::GL_DEBUG_SEVERITY_MEDIUM:       return "medium";
        case graphics::opengl::GL_DEBUG_SEVERITY_LOW:          return "low";
        case graphics::opengl::GL_DEBUG_SEVERITY_NOTIFICATION: return "notification";
        default:                             return "unknown";
    }
}
