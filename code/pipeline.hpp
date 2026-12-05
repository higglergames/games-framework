#pragma once

#include "opengl_functions.hpp"

// The fixed-function render state used while drawing. Only depth testing for now.
class Pipeline
{
public:
    struct settings
    {
        bool depth_test { };
    };

    explicit Pipeline(const settings& settings);

    // Sets the OpenGL state to match these settings.
    void apply() const;

private:
    settings m_settings;
};
