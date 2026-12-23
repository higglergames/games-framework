#pragma once

#include "interface_transform.hpp"
#include "sprite_renderer.hpp"
#include "text_renderer.hpp"
#include "core/vec2.hpp"
#include "platforms/window_input.hpp"

// How a control is drawn away from its usual look, such as while a panel grows into place or a badge turns and fades. A
// Tween can drive each value. { } is the usual look.
struct control_look
{
    // Whether it changes nothing.
    [[nodiscard]] bool is_usual() const;

    // How large it is drawn: 0 for nothing, 1 for its own size.
    float scale { 1.0f };

    // How far it is turned, in radians, clockwise on the screen.
    float rotation { };

    // How much it covers what is behind it, from 0 for nothing to 1 as usual. Everything in it fades on its own, so
    // halfway a panel shows through its buttons.
    float opacity { 1.0f };

    // The point it is scaled and turned around, from (0, 0) at its top left corner to (1, 1) at its bottom right one.
    core::vec2 pivot { 0.5f, 0.5f };
};

// A piece of user interface on the screen, such as a button, a label or a layout group of other controls. It is
// placed in interface pixels from the window's top left corner, by a layout group or by hand with place(). An
// interface pixel is WindowInput::interface_scale() of the window's pixels, so the interface keeps its size on
// screen at any display scale, and shrinks in a window too small for it: every size and position here, and in the
// controls, is in them.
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

    // Puts its pivot at position, at its preferred size, with its top left corner on whole pixels so it stays sharp.
    // pivot is a point of the control, from (0, 0) at its top left corner to (1, 1) at its bottom right one, so
    // (0.5, 0.5) centres it on position. Place it again when what it shows changes its size.
    void place(const core::vec2& position, const core::vec2& pivot);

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

    // Whether the keyboard focus can be moved to it, in a layout group with keyboard_focus on, such as a button
    // or a slider.
    [[nodiscard]] virtual bool focusable() const;

    // Adds it to the list if it is focusable, or a layout group's focusable controls inside it, in order.
    virtual void collect_focusable(std::vector<Control*>& controls);

    // Uses a key pressed, or repeating, while it has the keyboard focus, such as Enter clicking a button, during
    // its layout group's update after its own. Enter and Space come once per press, without repeats. Returns
    // whether it used the key: one it doesn't use, such as Right on a button, moves the focus instead.
    virtual bool use_key(platform::Key key);

    // Whether it has the keyboard focus. It looks as it does with the mouse over it.
    [[nodiscard]] bool focused() const;

    // Given or taken by its layout group.
    void set_focused(bool focused);

    // Scales, turns and fades it, with everything in it, such as a layout group's controls. The mouse follows, and
    // leaves it alone while its scale or opacity is 0, though the keyboard focus still reaches it. The space it takes
    // in a layout, its position() and its size() stay the same.
    void set_look(const control_look& look);

    [[nodiscard]] const control_look& look() const;

    // The group it is in, whose look it follows, which must outlive it, or null for none. Given by its layout group.
    void set_group(const Control* group);

    // Adds its sprites to the renderer with its look, which draws all of them at once in SpriteRenderer::draw().
    void draw_sprites(SpriteRenderer& renderer) const;

    // Adds its text to the renderer with its look, which draws all of it at once in TextRenderer::draw().
    void draw_text(TextRenderer& renderer) const;

    [[nodiscard]] const core::vec2& position() const;
    [[nodiscard]] const core::vec2& size() const;

    // Whether the point, in interface pixels from the window's top left corner, is on the control as it is drawn.
    [[nodiscard]] bool contains(const core::vec2& point) const;

protected:
    // Adds the control's own sprites and text, as with its usual look: draw_sprites() and draw_text() do the rest.
    virtual void add_sprites(SpriteRenderer& renderer) const;
    virtual void add_text(TextRenderer& renderer) const;

    // Where the mouse is, on the centre of its pixel, in interface pixels, or nothing while it hasn't been over the
    // window. It is where the control would have it with its usual look, so it goes with position() and size(), and
    // nothing while the control's scale or opacity is 0.
    [[nodiscard]] std::optional<core::vec2> mouse_position(const platform::WindowInput& input) const;

    // Whether the mouse is over the control and free for it. A mouse button held down since before the mouse came
    // over the control is dragging something else, such as the camera, which the control leaves alone. busy says
    // the control already has the mouse, such as a button pressed on it or a slider being dragged, so it keeps it
    // while the button stays down.
    [[nodiscard]] bool is_mouse_over(const platform::WindowInput& input, bool busy) const;

private:
    // What its look does to it where it is now.
    [[nodiscard]] interface_transform transform() const;

    // The point of the window without the control's look, and those of the groups it is in, or nothing if one of them
    // shows nothing.
    [[nodiscard]] std::optional<core::vec2> without_look(const core::vec2& point) const;

    // Whether the point, without its look, is on it.
    [[nodiscard]] bool covers(const core::vec2& point) const;

    core::vec2 m_position { };
    core::vec2 m_size { };

    control_look m_look;

    const Control* m_group { };

    bool m_focused { };
};
