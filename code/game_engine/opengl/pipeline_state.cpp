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

    graphics::opengl::Pipeline::depth_mask(m_settings.depth_write);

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

        using enum graphics::opengl::pipeline_blend_factor;

        graphics::opengl::Pipeline::blend_function(src_alpha, one_minus_src_alpha, one, one_minus_src_alpha);
    }
    else
    {
        graphics::opengl::Pipeline::disable(graphics::opengl::pipeline_option::blend);
    }
}

PipelineState::settings PipelineState::overlay_settings()
{
    return { .depth_test = false, .cull_back_faces = false, .srgb_framebuffer = false, .alpha_blending = true };
}
