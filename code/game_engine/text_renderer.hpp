#pragma once

#include "interface_transform.hpp"
#include "quad_batch.hpp"
#include "text_layout.hpp"
#include "core/rgb.hpp"
#include "core/vec2.hpp"
#include "mathematics/mat4.hpp"
#include "opengl/uniform_buffer.hpp"

// Draws text flat on the screen, placed in interface pixels (see Control), as one textured quad per glyph. Use it with the text
// shaders, and a PipelineState with alpha blending, no depth test and no sRGB framebuffer, after the scene: the
// shaders write sRGB, so the glyphs' edges blend as in an art tool.
//
// Text is gathered over the frame with add() and drawn all at once by draw(), in one draw call for each font,
// since each glyph's color is in its vertices. The glyphs come from TextLayouts, laid out once, so adding text is
// only copying its quads to where it goes. A frame can draw more than once, such as for a menu over other text;
// when a draw's text is still in the buffer from the same draw of an earlier frame, nothing is uploaded either.
class TextRenderer
{
public:
    struct settings
    {
        // How many glyphs the buffers hold at first. They grow when a frame has more.
        std::size_t glyph_capacity { 1024 };
    };

    explicit TextRenderer(const settings& settings);

    // The size of the area drawn into, in the window's pixels, and the interface scale, so everything added is in
    // interface pixels. Call it when the window changes size or scale. The fonts should be made at the same scale,
    // so each texel of their atlases covers one pixel of the window.
    void set_viewport_size(int width, int height, float interface_scale);

    // Moves, scales, turns and fades all the text added from now on, until it is set again. A Control sets it for its
    // look and puts the one before back.
    void set_transform(const interface_transform& transform);

    [[nodiscard]] const interface_transform& transform() const;

    // Adds the text with its top left corner at position, in interface pixels from the window's top left corner,
    // rounded to whole pixels of the window so the glyphs stay sharp. color is in linear color, like the lit shader's. The layout's
    // font must still be there at draw(). While the transform moves it, it isn't rounded, so it follows smoothly. Text added later is drawn over text added earlier.
    void add(const TextLayout& layout, const core::vec2& position, const core::rgb& color);

    // Call it at the start of each frame, before the first draw().
    void begin_frame();

    // Draws all the text added since the last draw, in the order it was added, and starts over.
    void draw();

private:
    struct text_vertex // TODO move this into a separate file
    {
        // In pixels from the window's top left corner.
        core::vec2 position { };

        // Where in the atlas, from 0 to 1.
        core::vec2 texture_coordinate { }; // TODO rename this to texcoords?

        // In linear color.
        core::rgb color { };

        // How much it covers what is behind it.
        float opacity { };
    };

    // This matches the std140 uniform block in the text shaders, as in Renderer.
    struct text_block
    {
        math::mat4 projection;
    };

    static_assert(sizeof(text_vertex) == 8 * sizeof(float));
    static_assert(sizeof(text_block) == 16 * sizeof(float));

    // How many of the window's pixels an interface pixel is, to round text to the window's pixels.
    float m_interface_scale { 1.0f };

    interface_transform m_transform;

    // The glyphs added since the last draw, one quad each, in runs of the same font.
    QuadBatch<text_vertex, FontAtlas> m_glyphs;

    UniformBuffer<text_block> m_text_buffer;
};
