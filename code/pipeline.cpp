#include "pipeline.hpp"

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

    if (m_settings.srgb_framebuffer)
    {
        glEnable(GL_FRAMEBUFFER_SRGB);
    }
    else
    {
        glDisable(GL_FRAMEBUFFER_SRGB);
    }
}
