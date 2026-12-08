#pragma once

#include "control.hpp"

// How a clickable control looks at the moment.
enum class ClickState
{
    // The mouse is elsewhere.
    Normal,

    // The mouse is over it, or it is held down with the mouse moved off, ready to click if the mouse comes back.
    Hovered,

    // The left mouse button went down on it and is still down, with the mouse over it.
    Pressed
};

// A control that is clicked: the left mouse button pressed and released over it. Moving off before releasing
// cancels the click, as with buttons everywhere. Buttons and checkboxes build on it.
class Clickable : public Control
{
public:
    void update(const platform::WindowInput& input) override;

    [[nodiscard]] bool has_mouse() const override;

    // Whether it was clicked at the last update.
    [[nodiscard]] bool clicked() const;

    [[nodiscard]] ClickState state() const;

private:
    // Over the control at the last update.
    bool m_hovered { };

    // The left mouse button went down on the control and hasn't been released since.
    bool m_held { };

    bool m_clicked { };
};
