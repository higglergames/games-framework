#pragma once

#include "buffer.hpp"
#include "core/rgb.hpp"
#include "font_atlas.hpp"
#include "mathematics/mat4.hpp"
#include "mathematics/vec2.hpp"
#include "opengl_functions.hpp"
#include "uniform_buffer.hpp"
#include "vertex_array.hpp"

// Draws text flat on the screen, placed in window pixels, as one textured quad per glyph. Use it with the text
// shaders, and a Pipeline with alpha blending and no depth test, after the scene.
class TextRenderer
{
public:
    struct settings
    {
        // How many glyphs one draw call holds. Longer text is drawn in more calls.
        std::size_t glyphs_per_draw { 1024 };
    };

    TextRenderer(const OpenGLFunctions& opengl, const settings& settings);

    // It owns its buffers and vertex array, which can't be copied.
    TextRenderer(const TextRenderer&)            = delete;
    TextRenderer& operator=(const TextRenderer&) = delete;

    // The size of the area drawn into, in pixels. Call it when the window changes size.
    void set_viewport_size(int width, int height);

    // Draws UTF-8 text with its first line's top left corner at position, in pixels from the window's top left
    // corner. \n starts a new line. color is in linear color, like the lit shader's.
    void draw(const FontAtlas& atlas, std::string_view text, const math::vec2& position, const core::rgb& color) const;

    // How wide and tall the text would be drawn: the width of its widest line, and its lines' height, in pixels.
    [[nodiscard]] static math::vec2 measure(const FontAtlas& atlas, std::string_view text);

private:
    struct text_vertex
    {
        // In pixels from the window's top left corner.
        math::vec2 position;

        // Where in the atlas, from 0 to 1.
        math::vec2 texture_coordinate;
    };

    // These match the std140 uniform block in the text shaders, as in Renderer.
    struct text_block
    {
        math::mat4 projection;
        core::rgb  color;
        float      unused { };
    };

    static_assert(sizeof(text_vertex) == 4 * sizeof(float));
    static_assert(sizeof(text_block) == 20 * sizeof(float));

    // The characters of UTF-8 text. Broken byte sequences become U+FFFD, which draws as the missing glyph.
    [[nodiscard]] static std::u32string decode_utf8(std::string_view text);

    // The two triangles of every quad, which never change: each glyph's 4 corners make 6 indices.
    [[nodiscard]] static std::vector<std::uint32_t> quad_indices(std::size_t quads);

    settings m_settings;

    // From window pixels to the screen, set by set_viewport_size.
    math::mat4 m_projection;

    Buffer      m_vertex_buffer;
    Buffer      m_index_buffer;
    VertexArray m_vertex_array;

    UniformBuffer<text_block> m_text_buffer;
};
