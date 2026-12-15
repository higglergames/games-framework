#pragma once

#include "buffer.hpp"
#include "opengl_functions.hpp"
#include "sprite_atlas.hpp"
#include "uniform_buffer.hpp"
#include "vertex_array.hpp"
#include "core/vec2.hpp"
#include "graphics/opengl/commands.hpp"
#include "mathematics/mat4.hpp"

// Draws sprites from SpriteAtlases flat on the screen, placed in window pixels, as one textured quad each. Use it
// with the sprite shaders, and a PipelineState with alpha blending and no depth test.
//
// Sprites are gathered with add() and add_sliced() and drawn all at once by draw(), in one draw call for each run
// of sprites from the same atlas. Sprites added later cover the earlier ones. When everything added is the same as
// at the last draw, nothing is uploaded either.
class SpriteRenderer
{
public:
    struct settings
    {
        // How many sprites the buffers hold at first. They grow when a frame has more.
        std::size_t sprite_capacity { 256 };
    };

    // Where and how to draw a sprite.
    struct sprite_placement
    {
        // Where the pivot goes, in pixels from the window's top left corner.
        core::vec2 position;

        // How much larger than its size in the atlas to draw it, across and down. Negative mirrors it.
        core::vec2 scale { 1.0f, 1.0f };

        // How far to turn it around the pivot, in radians, clockwise on the screen.
        float rotation { };

        // The point it is placed by and turns around, from (0, 0) at its top left corner to (1, 1) at its
        // bottom right one.
        core::vec2 pivot { 0.5f, 0.5f };

        // How much it covers what is behind it: 1 as the atlas has it, 0.5 lets half of what is behind show, 0
        // hides it.
        float opacity { 1.0f };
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

    // Adds one sprite of the atlas. The atlas must still be there at draw().
    void add(const SpriteAtlas& atlas, const SpriteAtlas::sprite& sprite, const sprite_placement& placement);

    // Adds the sprites, which must all be from the atlas, in order.
    void add(const SpriteAtlas& atlas, std::span<const sprite_draw> sprites);

    // Adds the sprite stretched over a rectangle without stretching its corners (nine-slicing), so one small
    // image with rounded corners or a border makes panels and buttons of any size. border is how many pixels
    // the corners reach in from each side of the sprite: its edges between them stretch along the rectangle's
    // sides and its middle both ways. The rectangle's top left corner is at position, in pixels from the
    // window's top left corner. Rectangles smaller than two borders shrink the corners to fit. Pieces with no
    // size, such as all but the middle with a border of 0, aren't added.
    void add_sliced(const SpriteAtlas& atlas, const SpriteAtlas::sprite& sprite, const core::vec2& position, const core::vec2& size, float border);

    // Draws everything added since the last draw, in the order it was added, and starts over.
    void draw();

private:
    struct sprite_vertex
    {
        // In pixels from the window's top left corner.
        core::vec2 position;

        // Where in the atlas, from 0 to 1.
        core::vec2 texture_coordinate;

        // What the sprite's alpha is multiplied by.
        float opacity { };
    };

    // This matches the std140 uniform block in the sprite shaders, as in Renderer.
    struct sprite_block
    {
        math::mat4 projection;
    };

    // Sprites one after the other from the same atlas, so they are drawn together.
    struct atlas_run
    {
        const SpriteAtlas* atlas        { };
        std::size_t        first_sprite { };
        std::size_t        sprites      { };
    };

    static_assert(sizeof(sprite_vertex) == 5 * sizeof(float));
    static_assert(sizeof(sprite_block) == 16 * sizeof(float));

    // Adds a quad from the atlas: its 4 corners, from the top left one clockwise on the screen, with their texture
    // coordinates, and how much it covers what is behind it.
    void add_quad(const SpriteAtlas& atlas, const std::array<core::vec2, 4>& positions, const std::array<core::vec2, 4>& texture_coordinates, float opacity);

    // Makes the buffers hold at least this many sprites, doubling their size until they do.
    void reserve(std::size_t sprites);

    // The two triangles of every quad, which never change: each sprite's 4 corners make 6 indices.
    [[nodiscard]] static std::vector<std::uint32_t> quad_indices(std::size_t quads);

    const OpenGLFunctions& m_opengl;

    // From window pixels to the screen, set by set_viewport_size.
    math::mat4 m_projection;

    // What has been added since the last draw.
    std::vector<sprite_vertex> m_vertices;
    std::vector<atlas_run>     m_runs;

    // What the vertex buffer holds, to skip uploading the same vertices again.
    std::vector<sprite_vertex> m_uploaded;

    // How many sprites the buffers hold.
    std::size_t m_capacity { };

    // Made again, larger, when a frame has more sprites than they hold.
    std::optional<Buffer> m_vertex_buffer;
    std::optional<Buffer> m_index_buffer;

    VertexArray                 m_vertex_array;
    UniformBuffer<sprite_block> m_sprite_buffer;
};
