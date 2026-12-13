#include "pipeline.hpp"

Pipeline::Pipeline(const OpenGLFunctions& opengl, const settings& settings)
    : m_opengl(opengl)
    , m_settings(settings)
{
}

void Pipeline::apply() const
{
    if (m_settings.depth_test)
    {
        m_opengl.enable(graphics::opengl::GL_DEPTH_TEST);
    }
    else
    {
        m_opengl.disable(graphics::opengl::GL_DEPTH_TEST);
    }

    if (m_settings.cull_back_faces)
    {
        // OpenGL culls back faces (GL_BACK), with counter-clockwise triangles as front faces (GL_CCW), by default.
        m_opengl.enable(graphics::opengl::GL_CULL_FACE);
    }
    else
    {
        m_opengl.disable(graphics::opengl::GL_CULL_FACE);
    }

    if (m_settings.srgb_framebuffer)
    {
        m_opengl.enable(graphics::opengl::GL_FRAMEBUFFER_SRGB);
    }
    else
    {
        m_opengl.disable(graphics::opengl::GL_FRAMEBUFFER_SRGB);
    }

    if (m_settings.alpha_blending)
    {
        // The new color times its alpha, plus the old color times 1 - alpha.
        m_opengl.enable(graphics::opengl::GL_BLEND);
        m_opengl.blend_func(graphics::opengl::GL_SRC_ALPHA, graphics::opengl::GL_ONE_MINUS_SRC_ALPHA);
    }
    else
    {
        m_opengl.disable(graphics::opengl::GL_BLEND);
    }
}
