#pragma once

#include "audio.hpp"
#include "tween.hpp"
#include "controls/button.hpp"
#include "controls/checkbox.hpp"
#include "controls/label.hpp"
#include "controls/layout_group.hpp"
#include "controls/slider.hpp"
#include "core/colors.hpp"

// The game's options menu, in a panel in the middle of the window over a darkened scene: sliders for the overall,
// music and sound effect volumes, which change the Audio as they move, a fullscreen checkbox, and buttons to go
// back to the game or quit. Tab and the arrows move between them, Enter or Space clicks, and Left and Right move
// a slider.
//
// It doesn't open itself: the game opens and closes it, such as with Escape, and while it is open the game leaves
// the mouse and keyboard to it.
class OptionsMenu
{
public:
    // The sprites, font and colors of the menu.
    struct style
    {
        // The atlas the sprites are in, which must outlive the menu, like the font.
        const SpriteAtlas* atlas { };

        // Nine-sliced behind the menu's controls.
        const SpriteAtlas::sprite* panel { };
        float                      panel_border { 10.0f };

        // Stretched over the whole window behind the panel, such as a see-through black that darkens the scene,
        // or nothing.
        const SpriteAtlas::sprite* shade { };

        Button::style   button;
        Slider::style   slider;
        Checkbox::style checkbox;

        // The text's font. Without one, the menu has no title, names or values.
        const FontAtlas* font { };

        // In linear color, like the text renderer's.
        core::rgb title_color { 1.0f, 0.85f, 0.3f };
        core::rgb text_color  { core::colors::white };
    };

    struct settings
    {
        std::string title { "Options" };

        // Played when a button is clicked, and when the effects volume changes, at most about 7 times a second,
        // to hear how loud effects are. It must outlive the menu, like the toggle sound, played when the checkbox
        // is clicked.
        const Sound* click_sound  { };
        const Sound* toggle_sound { };

        // Whether the fullscreen checkbox starts ticked.
        bool fullscreen { };

        float slider_width { 220.0f };
    };

    // The audio must outlive the menu. Its sliders start at the audio's volumes. Throws if the style is missing
    // its panel or a sprite its buttons or sliders need.
    OptionsMenu(Audio& audio, const style& style, const settings& settings);

    // Its controls do things to it, so it stays where it is made.
    OptionsMenu(const OptionsMenu&)            = delete;
    OptionsMenu& operator=(const OptionsMenu&) = delete;

    // The panel grows and fades into place, and can be used at once. Closing hides it at once.
    void open();
    void close();

    [[nodiscard]] bool is_open() const;

    // Places the panel in the middle of the window and follows the mouse, while it is open. The Back button closes
    // it.
    void update(const platform::WindowInput& input, std::chrono::duration<float> elapsed, const core::vec2& window_size);

    // Whether the Quit button was clicked at the last update.
    [[nodiscard]] bool quit_requested() const;

    // Whether the fullscreen checkbox was switched at the last update, by a click or a key, for the game to
    // switch the window to fullscreen(). Never while it is closed.
    [[nodiscard]] bool fullscreen_toggled() const;

    [[nodiscard]] bool fullscreen() const;

    // Ticks the checkbox or not, such as when a shortcut switched the window.
    void set_fullscreen(bool fullscreen);

    // Whether it is taking the mouse and keyboard: all the while it is open, since it covers the window.
    [[nodiscard]] bool has_input() const;

    // Adds the shade and the panel to the renderer, while it is open.
    void draw_sprites(SpriteRenderer& renderer, const core::vec2& window_size) const;

    // Adds its text to the renderer, while it is open.
    void draw_text(TextRenderer& renderer) const;

private:
    // A volume's row: its name, its slider and its value, in percent.
    struct volume_row
    {
        Slider* slider { };
        Label*  value  { };
    };

    // Adds a row with the volume's name, a slider starting at volume, and its value. Calls set with the slider's
    // value straight away, as the slider keeps to its steps and can start a little off volume, and again whenever
    // it moves, so the audio always plays what the slider shows. Returns the slider.
    Slider& add_volume_row(std::string_view name, float volume, std::function<void(float)> set);

    // Shows the value in percent, such as "75%".
    static void show_value(const volume_row& row);

    void play(const Sound* sound) const;

    // Arranges the panel in the middle of the window.
    void place_panel(const core::vec2& window_size);

    // Shows the panel as far into place as it has got since opening.
    void show_growth();

    Audio&   m_audio;
    style    m_style;
    settings m_settings;

    LayoutGroup m_panel;

    // How far the panel has got into place since opening: 0 at the start, 1 in place.
    Tween<float> m_growth;

    // Every row's names, sliders and values, the same height, with the names and values the same width.
    float m_row_height  { };
    float m_name_width  { };
    float m_value_width { };

    Checkbox* m_fullscreen_checkbox { };
    Button*   m_back_button         { };
    Button*   m_quit_button         { };

    bool m_open           { };
    bool m_quit_requested { };

    // Whether the effects volume changed since its click last played, and how long ago that was. Long enough at the
    // start, so the first change clicks at once.
    bool                         m_effects_click_wanted { };
    std::chrono::duration<float> m_since_effects_click  { std::chrono::hours { 1 } };

    // The window size the panel was last arranged for, which it is arranged again only when this changes, or
    // nothing while it needs arranging, such as after opening before any update.
    std::optional<core::vec2> m_arranged_for;

    // The window size at the last update, open or not, so open() can place the panel at once. Nothing before the
    // first update.
    std::optional<core::vec2> m_window_size;
};
