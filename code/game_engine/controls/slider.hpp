#pragma once

#include "control.hpp"
#include "sprite_atlas.hpp"

// A control that picks a value in a range by dragging a handle along a track, such as a volume. Pressing anywhere
// on it moves the handle there and drags it until the left mouse button is released, even with the mouse off the
// slider. Turning the mouse wheel over it moves the handle a step at a time. With the keyboard focus, Left and
// Right move it a step, and Home and End to the ends.
//
// It shows no text: put a label beside it, and change the label from an on_change action to show the value.
class Slider final : public Control
{
public:
    // The sprites of a slider, which many sliders can share.
    struct style
    {
        // The atlas the sprites are in, which must outlive the slider. The track is nine-sliced to the slider's
        // width, and the fill over it from the left up to the handle, which is drawn at the size of its sprite.
        const SpriteAtlas*         atlas          { };
        const SpriteAtlas::sprite* track          { };
        const SpriteAtlas::sprite* fill           { };
        const SpriteAtlas::sprite* handle         { };
        const SpriteAtlas::sprite* handle_hovered { };

        // How many pixels in from each end the track's and fill's rounded ends reach.
        float border { 5.0f };
    };

    struct settings
    {
        float minimum { 0.0f };
        float maximum { 1.0f };
        float value   { };

        // Values are kept to whole steps from the minimum, or any value with 0.
        float step { };

        // How far one notch of the mouse wheel moves it, as a part of the range. Left and Right move it by step,
        // or by this without one.
        float wheel_step { 0.05f };

        // The smallest size it takes, in pixels. It is at least as tall as its handle.
        core::vec2 minimum_size { 160.0f, 22.0f };
    };

    // Throws if the style is missing its atlas or a sprite, or the range is empty or not finite.
    Slider(const settings& settings, const style& style);

    [[nodiscard]] core::vec2 preferred_size() const override;

    void update(const platform::WindowInput& input, std::chrono::duration<float> elapsed) override;

    [[nodiscard]] bool has_mouse() const override;

    void cancel_input() override;

    [[nodiscard]] bool focusable() const override;

    // Left, Right, Home and End move the handle.
    bool use_key(platform::Key key) override;

    void draw_sprites(SpriteRenderer& renderer) const override;

    [[nodiscard]] float value() const;

    // Where the value is in the range, from 0 at the minimum to 1 at the maximum.
    [[nodiscard]] float fraction() const;

    // Moves the handle without the mouse, kept in the range and to whole steps, and to the minimum if the value is
    // NaN. This runs no actions and changed() doesn't report it.
    void set_value(float value);

    // Whether the mouse or the keyboard changed the value at the last update.
    [[nodiscard]] bool changed() const;

    // Whether the handle is being dragged.
    [[nodiscard]] bool dragging() const;

    // Runs the action with the new value each time the mouse or the keyboard changes it, during update. Actions
    // run in the order they were added. Anything they use must outlive the slider, or the action. As with
    // Clickable::on_click, an action may add actions and controls, but it mustn't destroy the slider or anything
    // that holds it.
    //
    //     volume_slider.on_change([&audio](const float volume) { audio.set_volume(volume); });
    void on_change(std::function<void(float)> action);

private:
    // The value in the range and to whole steps.
    [[nodiscard]] float kept_in_range(float value) const;

    // The value with the handle's middle at x, in pixels from the window's left edge.
    [[nodiscard]] float value_at(float x) const;

    // How far the handle's middle moves, from the left end to the right end, in pixels from the window's left edge.
    // A slider narrower than its handle has no travel, and both ends are its middle.
    [[nodiscard]] float  left_end() const;
    [[nodiscard]] float right_end() const;

    // How far each end is in from the slider's edges: half the handle, or half the slider if that is narrower.
    [[nodiscard]] float handle_inset() const;

    // Sets the value from the mouse or the keyboard, reporting it if it changed.
    void change_to(float value);

    settings m_settings;
    style    m_style;

    // Over the slider at the last update.
    bool m_hovered { };

    // The left mouse button went down on the slider and hasn't been released since.
    bool m_dragging { };

    bool m_changed { };

    // The part of the wheel's turns that rounding to whole steps hasn't used yet, in the value's units.
    float m_wheel_leftover { };

    std::vector<std::function<void(float)>> m_change_actions; // TODO think if we want to have many actions? or just a single one per controller
};
