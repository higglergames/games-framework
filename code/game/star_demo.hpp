#pragma once

#include "audio.hpp"
#include "sprite_particle_system.hpp"
#include "sprite_renderer.hpp"
#include "text_renderer.hpp"
#include "controls/button.hpp"
#include "controls/checkbox.hpp"
#include "controls/label.hpp"
#include "controls/layout_group.hpp"
#include "controls/text_field.hpp"

// The demo of the interface and the sprites: a panel of icons in the bottom left corner, a star turning in the
// bottom right one and throwing sparkles, and a panel in the top right corner that controls the star. That panel
// has a title, a text field and a button that rename the star, buttons that stop it and turn it around, its speed,
// buttons that change the speed, and checkboxes that show and hide the icons and the status text.
class StarDemo
{
public:
    // The sprites the demo draws, and the interface's styles.
    struct style
    {
        // The atlas every sprite is in, which must outlive the demo, like the font.
        const SpriteAtlas* atlas { };

        Button::style   button;
        Checkbox::style checkbox;

        // Without a font, the panel has no title, name field or speed.
        const FontAtlas* font { };
    };

    // The sounds the buttons and checkboxes play, which must outlive the demo, like the audio, or nothing.
    struct sounds
    {
        Audio*       audio  { };
        const Sound* click  { };
        const Sound* toggle { };
    };

    // Throws if the atlas is missing a sprite the demo draws.
    StarDemo(const style& style, const sounds& sounds);

    // Its controls and its sparkles' floor refer back to it, so it stays where it is made.
    StarDemo(const StarDemo&)            = delete;
    StarDemo& operator=(const StarDemo&) = delete;

    // Arranges the panel again at the next update, such as when the window changes size.
    void arrange_again();

    // Moves the star and the sparkles on by elapsed. The panel follows the mouse and keyboard only when
    // take_input is true, such as while the options menu is closed. Everything is placed in a window of
    // window_size, in interface pixels.
    void update(const platform::WindowInput& input, std::chrono::duration<float> elapsed, const core::vec2& window_size, bool take_input);

    // Whether the panel is taking the mouse or the keyboard, which the scene and shortcuts then leave alone.
    [[nodiscard]] bool has_mouse() const;
    [[nodiscard]] bool has_keyboard() const;

    // Lets go of the mouse, such as when the options menu opens over it. The name field keeps the keyboard if it is
    // being typed in, so typing goes on when the menu closes.
    void cancel_input();

    // Whether the "Show the status" checkbox is ticked.
    [[nodiscard]] bool shows_status() const;

    // Adds the icons, the star and the sparkles, while they are shown, and the panel to the renderer.
    void draw_sprites(SpriteRenderer& renderer) const;

    // Adds the panel's text to the renderer.
    void draw_text(TextRenderer& renderer) const;

private:
    // The star's name, its speed, and what the buttons did, at the last update.
    void follow_controls();

    // At its size, in the top right corner, when it changed.
    void arrange_panel();

    // How fast the star turns, for the panel.
    [[nodiscard]] std::string speed_text() const;

    // Where the panel of icons goes, in the bottom left corner.
    [[nodiscard]] core::vec2 icons_corner() const;

    // Where the star goes, in the bottom right corner, level with the middle of the panel of icons.
    [[nodiscard]] core::vec2 star_position() const;

    style m_style;

    const SpriteAtlas::sprite& m_icons_panel;
    const SpriteAtlas::sprite& m_heart;
    const SpriteAtlas::sprite& m_coin;
    const SpriteAtlas::sprite& m_gem;
    const SpriteAtlas::sprite& m_star;

    // How the star turns: its angle in radians, in turns per second, and which way.
    float m_angle     { };
    float m_speed     { 0.25f };
    float m_direction { 1.0f };
    bool  m_spinning  { true };

    LayoutGroup m_panel;

    // Only with a font.
    Label*     m_title_label   { };
    Label*     m_speed_label   { };
    TextField* m_name_field    { };
    Button*    m_rename_button { };

    Button*   m_spin_button    { };
    Button*   m_reverse_button { };
    Button*   m_slower_button  { };
    Button*   m_faster_button  { };
    Checkbox* m_show_icons     { };
    Checkbox* m_show_status    { };

    // Whether the panel must be arranged again: at the start, when the window changes size, and when its labels
    // change, which can change its size.
    bool m_panel_changed { true };

    // The window's size at the last update, in interface pixels, which the sparkles land on the bottom of.
    core::vec2 m_window_size { };

    // Small stars, coins and gems thrown up and to the left from the star, which fall back turning, land on the
    // bottom of the window, and fade out.
    SpriteParticleSystem m_sparkles;
};
