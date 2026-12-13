#pragma once

#include "buffer.hpp"
#include "commands.hpp"
#include "opengl_functions.hpp"
#include "text_layout.hpp"
#include "uniform_buffer.hpp"
#include "vertex_array.hpp"
#include "core/rgb.hpp"
#include "core/vec2.hpp"
#include "mathematics/mat4.hpp"

// Draws text flat on the screen, placed in window pixels, as one textured quad per glyph. Use it with the text
// shaders, and a Pipeline with alpha blending and no depth test, after the scene.
//
// Text is gathered over the frame with add() and drawn all at once by draw(), in one draw call for each font,
// since each glyph's color is in its vertices. The glyphs come from TextLayouts, laid out once, so adding text is
// only copying its quads to where it goes. When everything added is the same as at the last draw, nothing is
// uploaded either.
class TextRenderer
{
public:
    struct settings
    {
        // How many glyphs the buffers hold at first. They grow when a frame has more.
        std::size_t glyph_capacity { 1024 };
    };

    TextRenderer(const OpenGLFunctions& opengl, const settings& settings);

    // It owns its buffers and vertex array, which can't be copied.
    TextRenderer(const TextRenderer&)            = delete;
    TextRenderer& operator=(const TextRenderer&) = delete;

    // The size of the area drawn into, in pixels. Call it when the window changes size.
    void set_viewport_size(int width, int height);

    // Adds the text with its top left corner at position, in pixels from the window's top left corner, rounded
    // to whole pixels so the glyphs stay sharp. color is in linear color, like the lit shader's. The layout's
    // font must still be there at draw(). Text added later is drawn over text added earlier.
    void add(const TextLayout& layout, const core::vec2& position, const core::rgb& color);

    // Draws all the text added since the last draw, in the order it was added, and starts over.
    void draw();

private:
    struct text_vertex
    {
        // In pixels from the window's top left corner.
        core::vec2 position;

        // Where in the atlas, from 0 to 1.
        core::vec2 texture_coordinate;

        // In linear color.
        core::rgb color;
    };

    // This matches the std140 uniform block in the text shaders, as in Renderer.
    struct text_block
    {
        math::mat4 projection;
    };

    // Glyphs one after the other that use the same font, so they are drawn together.
    struct font_run
    {
        const FontAtlas* font        { };
        std::size_t      first_glyph { };
        std::size_t      glyphs      { };
    };

    static_assert(sizeof(text_vertex) == 7 * sizeof(float));
    static_assert(sizeof(text_block) == 16 * sizeof(float));

    // Makes the buffers hold at least this many glyphs, doubling their size until they do.
    void reserve(std::size_t glyphs);

    // The two triangles of every quad, which never change: each glyph's 4 corners make 6 indices.
    [[nodiscard]] static std::vector<std::uint32_t> quad_indices(std::size_t quads);

    const OpenGLFunctions& m_opengl;

    // From window pixels to the screen, set by set_viewport_size.
    math::mat4 m_projection;

    // What has been added since the last draw.
    std::vector<text_vertex> m_vertices;
    std::vector<font_run>    m_runs;

    // What the vertex buffer holds, to skip uploading the same vertices again.
    std::vector<text_vertex> m_uploaded;

    // How many glyphs the buffers hold.
    std::size_t m_capacity { };

    // Made again, larger, when a frame has more glyphs than they hold.
    std::optional<Buffer> m_vertex_buffer;
    std::optional<Buffer> m_index_buffer;

    VertexArray               m_vertex_array;
    UniformBuffer<text_block> m_text_buffer;

    Commands m_commands;
};
