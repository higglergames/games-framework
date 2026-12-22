#pragma once

#include "opengl_functions.hpp"

// Every uniform block binding point and texture unit the framework uses, in one place. The shaders get the same
// names: ShaderStage defines each one after the #version line, so a shader writes layout(binding = CAMERA_BLOCK)
// rather than a number of its own.
class ShaderBindings
{
public:
    // Uniform block binding points, used with UniformBuffer.
    static constexpr graphics::opengl::GLuint CAMERA_BLOCK   = 0;
    static constexpr graphics::opengl::GLuint MODEL_BLOCK    = 1;
    static constexpr graphics::opengl::GLuint LIGHT_BLOCK    = 2;
    static constexpr graphics::opengl::GLuint MATERIAL_BLOCK = 3;
    static constexpr graphics::opengl::GLuint TEXT_BLOCK     = 4;
    static constexpr graphics::opengl::GLuint SPRITE_BLOCK   = 5;
    static constexpr graphics::opengl::GLuint SPLASH_BLOCK   = 6;

    // Shader storage buffer binding points, which are numbered apart from the uniform blocks'.
    static constexpr graphics::opengl::GLuint INSTANCE_STORAGE = 0;

    // Texture units, used with Texture::bind and TextureSampler::bind.
    static constexpr graphics::opengl::GLuint SHADOW_MAP_UNIT   = 0;
    static constexpr graphics::opengl::GLuint FONT_ATLAS_UNIT   = 1;
    static constexpr graphics::opengl::GLuint SPRITE_ATLAS_UNIT = 2;
    static constexpr graphics::opengl::GLuint SPLASH_LOGO_UNIT  = 3;

    // One #define line for each binding point and texture unit, for ShaderStage to put in every shader.
    [[nodiscard]] static std::string glsl_definitions();

private:
    struct binding
    {
        std::string_view         name  { };
        graphics::opengl::GLuint index { };
    };

    static constexpr std::array BLOCKS
    {
        binding { "CAMERA_BLOCK",   CAMERA_BLOCK },
        binding { "MODEL_BLOCK",    MODEL_BLOCK },
        binding { "LIGHT_BLOCK",    LIGHT_BLOCK },
        binding { "MATERIAL_BLOCK", MATERIAL_BLOCK },
        binding { "TEXT_BLOCK",     TEXT_BLOCK },
        binding { "SPRITE_BLOCK",   SPRITE_BLOCK },
        binding { "SPLASH_BLOCK",   SPLASH_BLOCK }
    };

    static constexpr std::array STORAGE
    {
        binding { "INSTANCE_STORAGE", INSTANCE_STORAGE }
    };

    static constexpr std::array UNITS
    {
        binding { "SHADOW_MAP_UNIT",   SHADOW_MAP_UNIT },
        binding { "FONT_ATLAS_UNIT",   FONT_ATLAS_UNIT },
        binding { "SPRITE_ATLAS_UNIT", SPRITE_ATLAS_UNIT },
        binding { "SPLASH_LOGO_UNIT",  SPLASH_LOGO_UNIT }
    };

    template <std::size_t Count>
    [[nodiscard]] static constexpr bool all_different(const std::array<binding, Count>& bindings)
    {
        for (std::size_t first = 0; first < Count; ++first)
        {
            for (std::size_t second = first + 1; second < Count; ++second)
            {
                if (bindings[first].index == bindings[second].index)
                {
                    return false;
                }
            }
        }

        return true;
    }

    // Two blocks or two textures on the same number would replace each other.
    static_assert(all_different(BLOCKS), "Two uniform blocks share a binding point");
    static_assert(all_different(STORAGE), "Two storage buffers share a binding point");
    static_assert(all_different(UNITS), "Two textures share a texture unit");
};

// Holds a uniform block binding point for as long as it exists, so that a second UniformBuffer on the same point
// throws instead of silently taking it over from the first.
class UniformBlockClaim
{
public:
    explicit UniformBlockClaim(graphics::opengl::GLuint binding);
    ~UniformBlockClaim();

    // A copy would free the binding point twice.
    UniformBlockClaim(const UniformBlockClaim&)            = delete;
    UniformBlockClaim& operator=(const UniformBlockClaim&) = delete;

    [[nodiscard]] graphics::opengl::GLuint binding() const;

private:
    // The binding points held now. OpenGL is only used from the main thread.
    static std::vector<graphics::opengl::GLuint>& claimed();

    graphics::opengl::GLuint m_binding { };
};
