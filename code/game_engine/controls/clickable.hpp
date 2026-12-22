#pragma once

#include "control.hpp"

// How a clickable control looks at the moment.
enum class ClickState
{
    // The mouse is elsewhere, including while it is held down with the mouse moved off, as buttons usually look
    // then. Moving back over it makes it pressed again.
    Normal,

    // The mouse is over it, with the left mouse button up, or it has the keyboard focus.
    Hovered,

    // The left mouse button went down on it and is still down, with the mouse over it.
    Pressed
};

// A control that is clicked: the left mouse button pressed and released over it. Moving off before releasing
// cancels the click, as with buttons everywhere, and so does the window losing focus. With the keyboard focus,
// Enter or Space clicks it too. Buttons and checkboxes build on it.
class Clickable : public Control
{
public:
    void update(const platform::WindowInput& input, std::chrono::duration<float> elapsed) override;

    [[nodiscard]] bool has_mouse() const override;

    void cancel_input() override;

    [[nodiscard]] bool focusable() const override;

    // Enter and Space click it.
    bool use_key(platform::Key key) override;

    // Whether it was clicked at the last update.
    [[nodiscard]] bool clicked() const;

    [[nodiscard]] ClickState state() const;

    // Runs the action each time it is clicked, during update, after the control has done what a click does to it,
    // such as a checkbox ticking. Actions run in the order they were added. Anything they use must outlive the
    // control, or the action. An action may add actions, which run from the next click, and add controls to a
    // group, but it mustn't destroy its control or anything that holds it, such as its group or menu: close the
    // menu instead, or have the owner destroy it after the update.
    //
    //     button.on_click([&audio, &click] { audio.play(click, { }); });
    void on_click(std::function<void()> action);

protected:
    // What a click does to the control itself, before the actions run.
    virtual void on_clicked();

private:
    // Does what a click does: to the control, then the actions.
    void click();

    // TODO some enum for this?
    bool m_hovered { }; // Over the control at the last update.
    bool m_held    { }; // The left mouse button went down on the control and hasn't been released since.
    bool m_clicked { };

    std::vector<std::function<void()>> m_click_actions;
};
