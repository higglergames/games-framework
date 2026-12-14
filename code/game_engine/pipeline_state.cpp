#include "pipeline_state.hpp"

#include "graphics/opengl/pipeline.hpp"

PipelineState::PipelineState(const settings& settings)
    : m_settings(settings)
{
}

void PipelineState::apply() const
{
    if (m_settings.depth_test)
    {
        graphics::opengl::Pipeline::enable(graphics::opengl::pipeline_option::depth_test);
    }
    else
    {
        graphics::opengl::Pipeline::disable(graphics::opengl::pipeline_option::depth_test);
    }

    if (m_settings.cull_back_faces)
    {
        graphics::opengl::Pipeline::enable(graphics::opengl::pipeline_option::cull_face);
    }
    else
    {
        graphics::opengl::Pipeline::disable(graphics::opengl::pipeline_option::cull_face);
    }

    if (m_settings.srgb_framebuffer)
    {
        graphics::opengl::Pipeline::enable(graphics::opengl::pipeline_option::framebuffer_srgb);
    }
    else
    {
        graphics::opengl::Pipeline::disable(graphics::opengl::pipeline_option::framebuffer_srgb);
    }

    if (m_settings.alpha_blending)
    {
        graphics::opengl::Pipeline::enable(graphics::opengl::pipeline_option::blend);

        graphics::opengl::glBlendFuncSeparate(graphics::opengl::GL_SRC_ALPHA, graphics::opengl::GL_ONE_MINUS_SRC_ALPHA,
                                              graphics::opengl::GL_ONE,       graphics::opengl::GL_ONE_MINUS_SRC_ALPHA);
    }
    else
    {
        graphics::opengl::Pipeline::disable(graphics::opengl::pipeline_option::blend);
    }
}
