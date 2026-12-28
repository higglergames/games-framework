#pragma once

// The fixed-function render state used while drawing.
class PipelineState
{
public:
    struct settings
    {
        bool depth_test { };

        // Records the depth of what is drawn, so things behind it are hidden. Turn it off for see-through
        // surfaces, which shouldn't hide what is drawn behind them after them. The depth buffer is only cleared
        // while it is on, so the pipeline applied before clearing must keep it.
        bool depth_write { true };

        // Skips triangles facing away from the camera, which can't be seen on closed objects. Front faces are the
        // ones whose corners go counter-clockwise on screen. Turn it off for single sided surfaces, such as a lone
        // plane, which would otherwise disappear when seen from behind.
        bool cull_back_faces { };

        // Turns the linear colors written to the framebuffer into sRGB for the screen. Needs a framebuffer that
        // supports it, which WindowContext asks for. The clear color is converted too, so give it in linear.
        bool srgb_framebuffer { };

        // Mixes what is drawn with what is already there by its alpha: alpha 1 covers it, 0 leaves it, and 0.5
        // gives half of each. For see-through things such as text, whose edges are partly covered pixels.
        bool alpha_blending { };
    };

    explicit PipelineState(const settings& settings);

    // Sets the OpenGL state to match these settings.
    void apply() const;

    // For sprites, text and the splash screen, which go over everything, with their partly covered edge pixels blended
    // into what is behind. Their shaders write sRGB themselves, so they blend in sRGB, as in an art tool: a 59% black
    // shade over white is the 105 it was drawn as, not the 172 blending in linear color gives.
    [[nodiscard]] static settings overlay_settings();

private:
    settings m_settings;
};
