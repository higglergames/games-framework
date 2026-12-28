#pragma once

#include "directional_light.hpp"
#include "mathematics/aabb.hpp"
#include "mathematics/mat4.hpp"
#include "opengl/framebuffer.hpp"
#include "opengl/opengl_functions.hpp"

#include "graphics/opengl/commands.hpp"
#include "graphics/opengl/sampler.hpp"
#include "graphics/opengl/texture.hpp"

// The scene's depth as seen from a directional light. Drawing the scene into it first, then comparing each
// pixel's distance from the light with it, shows which pixels something else hides from the light.
class ShadowMap
{
public:
    struct settings
    {
        // The width and height in texels. More gives sharper shadows, for more memory and drawing time.
        graphics::opengl::GLint size { 2048 };
    };

    ShadowMap(const OpenGLFunctions& opengl, const settings& settings);
    ~ShadowMap();

    // It owns its texture and framebuffer, which can't be copied.
    ShadowMap(const ShadowMap&)            = delete;
    ShadowMap& operator=(const ShadowMap&) = delete;

    // Looks along the light at bounds from outside it, covering all of it, so everything inside bounds can
    // cast and receive shadows. bounds is in world space.
    void fit(const directional_light& light, const math::aabb& bounds);

    // Draws into the shadow map from now on, and clears it. Draw the scene with a shader that only writes depth,
    // placed by view_projection().
    void begin();

    // Makes the shadow map available to the shaders' sampler2DShadow with layout(binding = unit).
    void bind(graphics::opengl::GLuint unit) const;

    // Moves world positions to the light's view, with x, y and z from -1 to 1 inside the shadow map.
    [[nodiscard]] const math::mat4& view_projection() const;

    // How wide one texel is in the world. Shaders move points this far along their normal before looking them
    // up, so a surface doesn't shadow itself where it falls between texels (shadow acne).
    [[nodiscard]] float texel_size() const;

    // A small depth, about one texel's worth, that also keeps surfaces from shadowing themselves.
    [[nodiscard]] float depth_bias() const;

private:
    graphics::opengl::Texture m_depth;
    Framebuffer               m_framebuffer;
    graphics::opengl::Sampler m_sampler;

    math::mat4 m_view_projection;
    float      m_texel_size { };
    float      m_depth_bias { };
};
