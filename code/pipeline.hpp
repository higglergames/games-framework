#pragma once

#include "opengl_functions.hpp"

// The fixed-function render state used while drawing. Only depth testing for now.
class Pipeline
{
public:
    struct Settings
    {
        bool depth_test = false;
    };

    explicit Pipeline(const Settings& settings);

    // Sets the OpenGL state to match these settings.
    void apply() const;

private:
    Settings m_settings;
};
