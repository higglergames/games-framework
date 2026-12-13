#include "pipeline.hpp"

#include "opengl_functions.hpp"

Pipeline::Pipeline(const settings& settings)
    : m_settings(settings)
{
}

void Pipeline::apply() const
{
    if (m_settings.depth_test)
    {
        glEnable(graphics::opengl::GL_DEPTH_TEST);
    }
    else
    {
        glDisable(graphics::opengl::GL_DEPTH_TEST);
    }

    if (m_settings.cull_back_faces)
    {
        // OpenGL culls back faces (GL_BACK), with counter-clockwise triangles as front faces (GL_CCW), by default.
        glEnable(graphics::opengl::GL_CULL_FACE);
    }
    else
    {
        glDisable(graphics::opengl::GL_CULL_FACE);
    }

    if (m_settings.srgb_framebuffer)
    {
        glEnable(graphics::opengl::GL_FRAMEBUFFER_SRGB);
    }
    else
    {
        glDisable(graphics::opengl::GL_FRAMEBUFFER_SRGB);
    }

    if (m_settings.alpha_blending)
    {
        // The new color times its alpha, plus the old color times 1 - alpha.
        glEnable(graphics::opengl::GL_BLEND);
        glBlendFunc(graphics::opengl::GL_SRC_ALPHA, graphics::opengl::GL_ONE_MINUS_SRC_ALPHA);
    }
    else
    {
        glDisable(graphics::opengl::GL_BLEND);
    }
}
