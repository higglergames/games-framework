#pragma once

#include "opengl_functions.hpp"

// Owns one OpenGL object and its id. Each derived class says how its object is made and freed by defining
//
//     static GLuint create(const OpenGLFunctions& opengl, ...);
//     static void   destroy(const OpenGLFunctions& opengl, GLuint id);
//
// and making OpenGLObject<Derived> a friend. These are static rather than virtual because the base calls
// them from its constructor and destructor, where virtual calls never reach the derived class.
template <typename Derived>
class OpenGLObject
{
public:
    // Copying would leave two objects with the same id, and both would free it.
    OpenGLObject(const OpenGLObject&)            = delete;
    OpenGLObject& operator=(const OpenGLObject&) = delete;

    [[nodiscard]] graphics::opengl::GLuint id() const
    {
        return m_id;
    }

protected:
    // The extra arguments are passed on to Derived::create.
    template <typename... Arguments>
    explicit OpenGLObject(const OpenGLFunctions& opengl, Arguments&&... arguments)
        : m_opengl(opengl)
        , m_id(Derived::create(opengl, std::forward<Arguments>(arguments)...))
    {
    }

    // Also runs when the derived constructor throws, so the object is freed then too.
    ~OpenGLObject()
    {
        Derived::destroy(m_opengl, m_id);
    }

    [[nodiscard]] const OpenGLFunctions& opengl() const
    {
        return m_opengl;
    }

private:
    const OpenGLFunctions& m_opengl;
    graphics::opengl::GLuint                 m_id { };
};
