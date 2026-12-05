#pragma once

#include "opengl_functions.hpp"

// The fixed-function render state used while drawing.
class Pipeline
{
public:
    struct settings
    {
        bool depth_test { };

        // Skips triangles facing away from the camera, which can't be seen on closed objects. Front faces are the
        // ones whose corners go counter-clockwise on screen. Turn it off for single sided surfaces, such as a lone
        // plane, which would otherwise disappear when seen from behind.
        bool cull_back_faces { };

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
