#pragma once

#include "opengl_functions.hpp"

// The fixed-function render state used while drawing.
class Pipeline
{
public:
    struct settings
    {
        bool depth_test { };

        // Turns the linear colors written to the framebuffer into sRGB for the screen. Needs a framebuffer that
        // supports it, which WindowContext asks for. The clear color is converted too, so give it in linear.
        bool srgb_framebuffer { };
    };

    explicit Pipeline(const settings& settings);

    // Sets the OpenGL state to match these settings.
    void apply() const;

private:
    settings m_settings;
};
