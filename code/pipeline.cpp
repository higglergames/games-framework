#include "pipeline.hpp"

Pipeline::Pipeline(const Settings& settings)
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
}
