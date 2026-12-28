#pragma once

#include "control.hpp"
#include "font_atlas.hpp"
#include "sprite_atlas.hpp"
#include "text_layout.hpp"
#include "math/colors.hpp"

// A control to type a line of text in. Clicking it gives it the keyboard (focus), with a blinking caret where
// typing goes; clicking elsewhere or Escape takes the keyboard away again.
//
// While it has the keyboard:
//
//     typing                   inserts at the caret
//     Backspace, Delete        delete the character before or after the caret
//     Left, Right              move the caret, by a word with Control held
//     Home, End                move the caret to the start or end
//     Enter                    submits the text, as submitted() reports
//
// Text longer than the field scrolls to keep the caret in view while the field has the keyboard, and shows from
// its start while it doesn't. When it is empty and doesn't have the keyboard, it shows a placeholder, such as
// "Type a name".
class TextField : public Control
{
public:
    // The sprites, font and colors of a text field, which many text fields can share.
    struct style
    {
        // The atlas the sprites are in, which must outlive the text field, like the font.
        const SpriteAtlas*         atlas   { };
        const SpriteAtlas::sprite* normal  { };
        const SpriteAtlas::sprite* focused { };

        // A white sprite, stretched into the caret.
        const SpriteAtlas::sprite* caret { };

        // How many pixels in from each side the sprites' corners reach.
        float border { 6.0f };

        const FontAtlas* font { };

        // In linear color, like the text renderer's.
        core::rgb text_color        { math::colors::white };
        core::rgb placeholder_color { 0.3f, 0.33f, 0.4f };

        // The space between the text and the field's edges, across and down, in pixels.
        core::vec2 padding { 10.0f, 6.0f };

        float caret_width { 1.0f };

        // How long the caret shows, and then hides, while nothing is typed. 0 or less keeps it shown, not
        // blinking.
        std::chrono::duration<float> caret_blink { 0.53f };
    };

    struct settings
    {
        // What it starts with, in UTF-8, as set_text() takes it. The field keeps it up to date as the text changes.
        std::string text;

        // Shown in place of the text while it is empty and doesn't have the keyboard.
        std::string placeholder;

        // The most characters it takes. Typing more does nothing.
        std::size_t maximum_length { 64 };

        // The smallest size it takes, in pixels. It is always tall enough for a line of text.
        core::vec2 minimum_size { 200.0f, 36.0f };
    };

    // Throws if the style is missing its atlas, a sprite or the font.
    TextField(const settings& settings, const style& style);

    [[nodiscard]] core::vec2 preferred_size() const override;

    // Also scrolls and lays the text out again for the new width, so it shows right even if it is drawn before its
    // next update.
    void arrange(const core::vec2& position, const core::vec2& size) override;

    void update(const platform::WindowInput& input, std::chrono::duration<float> elapsed) override;

    [[nodiscard]] bool has_mouse() const override;

    void cancel_input() override;
    [[nodiscard]] bool has_keyboard() const override;

    // The text, in UTF-8.
    [[nodiscard]] const std::string& text() const;

    // Replaces the text and puts the caret at its end. Control characters, such as line breaks and tabs, are left
    // out, as the field is a single line, and longer text is cut to the maximum length.
    void set_text(std::string_view text);

    // Whether Enter was pressed in it at the last update.
    [[nodiscard]] bool submitted() const;

    // Whether the text changed at the last update.
    [[nodiscard]] bool changed() const;

    // Gives it the keyboard, or takes it away, as clicking it or elsewhere does.
    void focus();
    void unfocus();

private:
    void add_sprites(SpriteRenderer& renderer) const override;
    void add_text(TextRenderer& renderer) const override;

    // Follows the editing keys and typed text while it has the keyboard.
    void edit(const platform::WindowInput& input);

    // Puts the character in at the caret, unless the text is as long as it can be.
    void type(char32_t character);

    // Does what an editing key does, such as Backspace deleting the character before the caret. by_word moves
    // the caret by a word for Left and Right, as when Control is held.
    void press(platform::Key key, bool by_word);

    // Where a caret index ends up when moving a word to the left or right: past any spaces, then past the word.
    [[nodiscard]] std::size_t previous_word_start() const;
    [[nodiscard]] std::size_t next_word_end() const;

    // How wide the characters from first up to last are drawn, in pixels. Quick, from where each one starts.
    [[nodiscard]] float text_width(std::size_t first, std::size_t last) const;

    // The caret index nearest to the x position, in pixels from the window's left edge.
    [[nodiscard]] std::size_t caret_index_at(float x) const;

    // Scrolls the text so the caret is in view, showing as much text as fits, while the field has the keyboard,
    // and to its start while it doesn't. Leaves it as it is while the field has no room for text, such as before
    // it is first arranged.
    void scroll();

    // Where the text starts, on whole pixels, and how wide it can be.
    [[nodiscard]] core::vec2 text_position() const;
    [[nodiscard]] float      text_space() const;

    // Shows the caret again and restarts its blinking, after it moves.
    void show_caret();

    // Lays out the characters that fit whole, from the first one shown, when the text, the scrolling or the
    // field's width changed since the last time.
    void lay_out_visible_text();

    // Copies the text into the settings, in UTF-8, and measures where each character starts, after it changes.
    void keep_text();

    // The style's font, checked before the layouts are made with it. Throws if there is none.
    [[nodiscard]] static const FontAtlas& font_of(const style& style);

    settings m_settings;
    style    m_style;

    std::u32string m_text;

    // Where each character starts, in interface pixels from the start of the text, and then where the text ends, so the
    // width of any run of characters is one subtraction.
    std::vector<float> m_character_starts;

    // Where typing goes: the characters before it.
    std::size_t m_caret { };

    // The first character shown, when the text is scrolled.
    std::size_t m_first_visible { };

    bool m_focused   { };
    bool m_hovered   { };
    bool m_submitted { };
    bool m_changed   { };

    // How long ago the caret last moved, which the blinking counts from: within one blink, on and off, so it
    // keeps its precision however long the field is up.
    std::chrono::duration<float> m_since_caret_moved { };

    // Whether the text changed since it was last laid out, and where it was scrolled to and how wide the field
    // was then.
    bool        m_text_changed   { true };
    std::size_t m_laid_out_first { };
    float       m_laid_out_space { };

    // The text that fits in the field, and the placeholder, laid out.
    TextLayout m_visible_text;
    TextLayout m_placeholder;
};
