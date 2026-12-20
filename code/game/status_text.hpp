#pragma once

#include "font_atlas.hpp"
#include "text_layout.hpp"
#include "text_renderer.hpp"

// The text over the scene: the status in the top left corner, starting with the frame rate, and a label beside a
// point, such as how far the gizmo has moved an object. White with a black shadow one pixel down and right, so it
// reads on the sky and the grass alike.
class StatusText
{
public:
    // The font must outlive it. Without one, there is no text to add.
    explicit StatusText(const FontAtlas* font);

    // Counts a frame shown at now, for the frame rate.
    void count_frame(std::chrono::steady_clock::time_point now);

    // Counts from now again, such as when the scene first shows.
    void restart_count(std::chrono::steady_clock::time_point now);

    // Adds the frame rate and then the lines to the renderer, in the top left corner. It is laid out again only
    // when it changes, such as when the frame rate is counted twice a second.
    void add_status(TextRenderer& renderer, std::string_view lines);

    // Adds the text up and to the right of anchor, kept inside the window, all in interface pixels.
    void add_label(TextRenderer& renderer, std::string_view text, const core::vec2& anchor, const core::vec2& window_size);

private:
    // Adds the layout at position with its shadow.
    static void add_with_shadow(TextRenderer& renderer, const TextLayout& layout, const core::vec2& position);

    // Only with a font.
    std::optional<TextLayout> m_status;
    std::optional<TextLayout> m_label;

    // Frames are counted for a while at a time, which keeps the number steady enough to read.
    std::chrono::steady_clock::time_point m_count_start { std::chrono::steady_clock::now() };
    int                                   m_frame_count       { };
    float                                 m_frames_per_second { };
};
