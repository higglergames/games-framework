#pragma once

#include "buffer.hpp"
#include "mathematics/mat4.hpp"
#include "mathematics/vec2.hpp"
#include "opengl_functions.hpp"
#include "sprite_atlas.hpp"
#include "uniform_buffer.hpp"
#include "vertex_array.hpp"

// Draws sprites from a SpriteAtlas flat on the screen, placed in window pixels, as one textured quad each. Use it
// with the sprite shaders, and a Pipeline with alpha blending and no depth test. Sprites drawn later cover the
// earlier ones.
class SpriteRenderer
{
public:
    struct settings
    {
        // How many sprites one draw call holds. More are drawn in more calls.
        std::size_t sprites_per_draw { 1024 };
    };

    // Where and how to draw a sprite.
    struct sprite_placement
    {
        // Where the pivot goes, in pixels from the window's top left corner.
        math::vec2 position;

        // How much larger than its size in the atlas to draw it, across and down. Negative mirrors it.
        math::vec2 scale { 1.0f, 1.0f };

        // How far to turn it around the pivot, in radians, clockwise on the screen.
        float rotation { };

        // The point it is placed by and turns around, from (0, 0) at its top left corner to (1, 1) at its
        // bottom right one.
        math::vec2 pivot { 0.5f, 0.5f };
    };

    // A sprite of the atlas being drawn, and where.
    struct sprite_draw
    {
        const SpriteAtlas::sprite* sprite { };
        sprite_placement           placement;
    };

    SpriteRenderer(const OpenGLFunctions& opengl, const settings& settings);

    // It owns its buffers and vertex array, which can't be copied.
    SpriteRenderer(const SpriteRenderer&)            = delete;
    SpriteRenderer& operator=(const SpriteRenderer&) = delete;

    // The size of the area drawn into, in pixels. Call it when the window changes size.
    void set_viewport_size(int width, int height);

    // Draws one sprite of the atlas.
    void draw(const SpriteAtlas& atlas, const SpriteAtlas::sprite& sprite, const sprite_placement& placement) const;

    // Draws the sprites, which must all be from the atlas, in order, in as few draw calls as fit.
    void draw(const SpriteAtlas& atlas, std::span<const sprite_draw> sprites) const;

    // Draws the sprite stretched over a rectangle without stretching its corners (nine-slicing), so one small
    // image with rounded corners or a border makes panels and buttons of any size. border is how many pixels
    // the corners reach in from each side of the sprite: its edges between them stretch along the rectangle's
    // sides and its middle both ways. The rectangle's top left corner is at position, in pixels from the
    // window's top left corner. Rectangles smaller than two borders shrink the corners to fit.
    void draw_sliced(const SpriteAtlas& atlas, const SpriteAtlas::sprite& sprite, const math::vec2& position, const math::vec2& size, float border) const;

private:
    struct sprite_vertex
    {
        // In pixels from the window's top left corner.
        math::vec2 position;

        // Where in the atlas, from 0 to 1.
        math::vec2 texture_coordinate;
    };

    // This matches the std140 uniform block in the sprite shaders, as in Renderer.
    struct sprite_block
    {
        math::mat4 projection;
    };

    static_assert(sizeof(sprite_vertex) == 4 * sizeof(float));
    static_assert(sizeof(sprite_block) == 16 * sizeof(float));

    // Adds a quad's 4 corners, from the top left one clockwise on the screen, with their texture coordinates.
    static void add_quad(std::vector<sprite_vertex>& vertices, const std::array<math::vec2, 4>& positions, const std::array<math::vec2, 4>& texture_coordinates);

    // Draws the quads, with the atlas, in as few draw calls as fit.
    void draw_quads(const SpriteAtlas& atlas, std::span<const sprite_vertex> vertices) const;

    // The two triangles of every quad, which never change: each sprite's 4 corners make 6 indices.
    [[nodiscard]] static std::vector<std::uint32_t> quad_indices(std::size_t quads);

    settings m_settings;

    // From window pixels to the screen, set by set_viewport_size.
    math::mat4 m_projection;

    Buffer      m_vertex_buffer;
    Buffer      m_index_buffer;
    VertexArray m_vertex_array;

    UniformBuffer<sprite_block> m_sprite_buffer;
};
