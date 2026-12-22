#pragma once

#include "opengl_functions.hpp"
#include "opengl_object.hpp"

// How a texel's color is picked when a texture is drawn larger or smaller than its size.
enum class TextureFilter // TODO move this into the graphics module also extend from GLenum?
{
    // The closest texel of the closest mipmap level, which gives sharp, blocky pixels. For pixel art.
    Nearest,

    // A blend of the closest texels, and of the two closest mipmap levels, which gives smooth results.
    Linear
};

// What happens to texture coordinates outside 0 to 1.
enum class TextureWrap : graphics::opengl::GLint // TODO move this into the graphics module | GLenum maybe?
{
    // The texture tiles.
    Repeat         = graphics::opengl::GL_REPEAT,

    // The texture tiles, mirrored every other time, so the tiles meet without a seam.
    MirroredRepeat = graphics::opengl::GL_MIRRORED_REPEAT,

    // The edge texels stretch outwards.
    ClampToEdge    = graphics::opengl::GL_CLAMP_TO_EDGE
};

// How the shaders read a texture: its filtering and wrapping. It is separate from the texture, so one sampler
// can be used with many textures, and one texture can be read in different ways.
class TextureSampler : public OpenGLObject<TextureSampler>
{
public:
    struct settings
    {
        TextureFilter filter { TextureFilter::Linear };
        TextureWrap   wrap   { TextureWrap::Repeat };

        // For depth textures read with a sampler2DShadow, such as shadow maps. Each read compares a depth with
        // the stored one, giving 1 where it is nearer or equal and 0 where it is farther. With Linear filtering,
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
