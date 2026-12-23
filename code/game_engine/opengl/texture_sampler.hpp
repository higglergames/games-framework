#pragma once

#include "opengl_functions.hpp"
#include "opengl_object.hpp"

#include "graphics/opengl/texture_sampler_enums.hpp"

class TextureSampler : public OpenGLObject<TextureSampler>
{
public:
    struct settings
    {
        // TODO remove the default values, opengl already has something by default
        graphics::opengl::texture_sampler_filter filter { graphics::opengl::texture_sampler_filter::linear };
        graphics::opengl::texture_sampler_wrap wrap { graphics::opengl::texture_sampler_wrap::repeat };

        // For depth textures read with a sampler2DShadow, such as shadow maps. Each read compares a depth with
        // the stored one, giving 1 where it is nearer or equal and 0 where it is farther. With linear filtering,
        // the 4 closest comparisons are blended, which softens shadow edges.
        bool compare_depth { };
    };

    TextureSampler(const OpenGLFunctions& opengl, const settings& settings);

    // Makes the shaders read whatever texture is bound to this unit with this sampler, in place of the
    // texture's own settings.
    void bind(graphics::opengl::GLuint unit) const;

private:
    friend class OpenGLObject<TextureSampler>;

    [[nodiscard]] static graphics::opengl::GLuint create(const OpenGLFunctions& opengl);
    static void                 destroy(const OpenGLFunctions& opengl, graphics::opengl::GLuint id);
};
