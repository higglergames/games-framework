#pragma once

#include "interface_transform.hpp"
#include "quad_batch.hpp"
#include "sprite_atlas.hpp"
#include "mathematics/mat4.hpp"
#include "opengl/uniform_buffer.hpp"
#include "core/vec2.hpp"

// Draws sprites from SpriteAtlases flat on the screen, placed in interface pixels (see Control), as one textured
// quad each. A sprite is drawn interface scale times its size in the atlas, so at 150% and more it is stretched. Use it
// with the sprite shaders, and a PipelineState with alpha blending, no depth test and no sRGB framebuffer: the
// shaders write sRGB, so see-through sprites blend as in an art tool.
//
// Sprites are gathered with add() and add_sliced() and drawn all at once by draw(), in one draw call for each run
// of sprites from the same atlas. Sprites added later cover the earlier ones. They are uploaded at every draw,
// without checking whether they changed, since moving sprites, such as the star and its sparkles, change every
// frame.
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
        core::vec2 position { };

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

    explicit SpriteRenderer(const settings& settings);

    // The size of the area drawn into, in the window's pixels, and the interface scale, so everything added is in
    // interface pixels. Call it when the window changes size or scale.
    void set_viewport_size(int width, int height, float interface_scale);

    // Moves, scales, turns and fades everything added from now on, until it is set again. A Control sets it for its
    // look and puts the one before back.
    void set_transform(const interface_transform& transform);

    [[nodiscard]] const interface_transform& transform() const;

    // Adds one sprite of the atlas. The atlas must still be there at draw().
    void add(const SpriteAtlas& atlas, const SpriteAtlas::sprite& sprite, const sprite_placement& placement);

    // Adds the sprites, which must all be from the atlas, in order.
    void add(const SpriteAtlas& atlas, std::span<const sprite_draw> sprites);

    // Adds the sprite stretched over a rectangle without stretching its corners (nine-slicing), so one small
    // image with rounded corners or a border makes panels and buttons of any size. border is how many pixels
    // the corners reach in from each side of the sprite: its edges between them stretch along the rectangle's
    // sides and its middle both ways. The rectangle's top left corner is at position, in pixels from the
    // window's top left corner. Rectangles smaller than two borders shrink the corners to fit. A border below 0
    // counts as 0. Pieces with no size, such as all but the middle with a border of 0, aren't added.
    void add_sliced(const SpriteAtlas& atlas, const SpriteAtlas::sprite& sprite, const core::vec2& position, const core::vec2& size, float border);

    // Call it at the start of each frame, before the first draw().
    void begin_frame();

    // Draws everything added since the last draw, in the order it was added, and starts over.
    void draw();

private:
    struct sprite_vertex
    {
        // In pixels from the window's top left corner.
        core::vec2 position { };

        // Where in the atlas, from 0 to 1.
        core::vec2 texture_coordinate { };

        // What the sprite's alpha is multiplied by.
        float opacity { };
    };

    // This matches the std140 uniform block in the sprite shaders, as in Renderer.
    struct sprite_block
    {
        math::mat4 projection;
    };

    static_assert(sizeof(sprite_vertex) == 5 * sizeof(float));
    static_assert(sizeof(sprite_block) == 16 * sizeof(float));

    // Adds a quad from the atlas, with the transform: its 4 corners, from the top left one clockwise on the screen, with their texture
    // coordinates, and how much it covers what is behind it.
    void add_quad(const SpriteAtlas& atlas, const std::array<core::vec2, 4>& positions, const std::array<core::vec2, 4>& texture_coordinates, float opacity);

    interface_transform m_transform;

    // The sprites added since the last draw, one quad each, in runs from the same atlas.
    QuadBatch<sprite_vertex, SpriteAtlas> m_sprites;

    UniformBuffer<sprite_block> m_sprite_buffer;
};
