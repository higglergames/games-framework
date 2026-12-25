#pragma once

#include "opengl_functions.hpp"
#include "opengl_object.hpp"

#include "graphics/opengl/sampler_enums.hpp"

class TextureSampler : public OpenGLObject<TextureSampler>
{
public:
    struct settings
    {
        // TODO remove the default values, opengl already has something by default
        graphics::opengl::sampler_filter filter { graphics::opengl::sampler_filter::linear };
        graphics::opengl::sampler_wrap wrap { graphics::opengl::sampler_wrap::repeat };

        // For depth textures read with a sampler2DShadow, such as shadow maps. Each read compares a depth with
        // the stored one, giving 1 where it is nearer or equal and 0 where it is farther. With linear filtering,
        // the 4 closest comparisons are blended, which softens shadow edges.
        bool compare_depth { };
    };

    TextureSampler(const OpenGLFunctions& opengl, const settings& settings);

    void bind(graphics::opengl::GLuint unit) const;

private:
    friend class OpenGLObject<TextureSampler>;

    [[nodiscard]] static graphics::opengl::GLuint create(const OpenGLFunctions& opengl);
    static void                 destroy(const OpenGLFunctions& opengl, graphics::opengl::GLuint id);
};
