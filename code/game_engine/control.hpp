#pragma once

#include "sprite_renderer.hpp"
#include "text_renderer.hpp"
#include "core/vec2.hpp"
#include "platforms/window_input.hpp"

// A piece of user interface on the screen, such as a button, a label or a layout group of other controls. It is
// placed in interface pixels from the window's top left corner, by a layout group or by hand with place(). An
// interface pixel is WindowInput::display_scale() of the window's pixels, so the interface keeps its size on
// screen at any display scale: every size and position here, and in the controls, is in them.
//
// Controls are drawn in two passes, so a whole interface switches between the sprite and text shaders only once:
// first every control's sprites, then every control's text.
class Control
{
public:
    Control() = default;

    // A layout group makes its controls in place and hands out references to them, so a control can't be copied
    // or moved.
    Control(const Control&)            = delete;
    Control& operator=(const Control&) = delete;

    virtual ~Control() = default;

    // The size it needs to show everything, in pixels. A layout group gives it this size along the group. Across
    // it, a stretching group gives it the group's inside width, more or less than this, and any other gives it
    // this size, or less when the group is narrower.
    [[nodiscard]] virtual core::vec2 preferred_size() const = 0;

    // Puts its top left corner at position and gives it the size, in pixels. Layout groups also place their
    // controls inside.
    virtual void arrange(const core::vec2& position, const core::vec2& size);

    // Puts its top left corner at position, at its preferred size.
    void place(const core::vec2& position);

    // Follows the mouse and keyboard, and moves anything animated on by the time the frame took. Call it every
    // frame, on the outermost control, before anything else that uses the mouse, which should leave it alone while
    // has_mouse() is true.
    virtual void update(const platform::WindowInput& input, std::chrono::duration<float> elapsed);

    // Whether the mouse is on the control, or busy with it, so a click there is meant for it rather than for what
    // is behind it.
    [[nodiscard]] virtual bool has_mouse() const;

    // Forgets the mouse: a hover, a button held down on it or a drag, without clicking or changing anything, and
    // what the last update reported. For when it stops being updated for a while, such as a menu closing, so
    // nothing left over fires when it comes back. A text field keeps the keyboard.
    virtual void cancel_input();

    // Whether the control takes the keyboard, such as a text field being typed in, so keys meant as shortcuts
    // elsewhere, such as W and E for the gizmo or Escape to quit, should be left alone.
    [[nodiscard]] virtual bool has_keyboard() const;

    // Adds its sprites to the renderer, which draws all of them at once in SpriteRenderer::draw().
    virtual void draw_sprites(SpriteRenderer& renderer) const;

    // Adds its text to the renderer, which draws all of it at once in TextRenderer::draw().
    virtual void draw_text(TextRenderer& renderer) const;

    [[nodiscard]] const core::vec2& position() const;
    [[nodiscard]] const core::vec2& size() const;

    // Whether the point, in pixels from the window's top left corner, is on the control.
    [[nodiscard]] bool contains(const core::vec2& point) const;

protected:
    // Where the mouse is, on the centre of its pixel, in interface pixels, or nothing while it hasn't been over the
    // window.
    [[nodiscard]] static std::optional<core::vec2> mouse_position(const platform::WindowInput& input);

    // Whether the mouse is over the control and free for it. A mouse button held down since before the mouse came
    // over the control is dragging something else, such as the camera, which the control leaves alone. busy says
    // the control already has the mouse, such as a button pressed on it or a slider being dragged, so it keeps it
    // while the button stays down.
    [[nodiscard]] bool is_mouse_over(const platform::WindowInput& input, bool busy) const;

private:
    core::vec2 m_position { };
    core::vec2 m_size { };
};
