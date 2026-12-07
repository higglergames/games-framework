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
        glEnable(GL_DEPTH_TEST);
    }
    else
    {
        glDisable(GL_DEPTH_TEST);
    }

    if (m_settings.cull_back_faces)
    {
        // OpenGL culls back faces (GL_BACK), with counter-clockwise triangles as front faces (GL_CCW), by default.
        glEnable(GL_CULL_FACE);
    }
    else
    {
        glDisable(GL_CULL_FACE);
    }

    if (m_settings.srgb_framebuffer)
    {
        glEnable(GL_FRAMEBUFFER_SRGB);
    }
    else
    {
        glDisable(GL_FRAMEBUFFER_SRGB);
    }

    if (m_settings.alpha_blending)
    {
        // The new color times its alpha, plus the old color times 1 - alpha.
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    else
    {
        glDisable(GL_BLEND);
    }
}
