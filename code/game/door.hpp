#pragma once

#include "scene_object.hpp"
#include "tween.hpp"

// A door of a house, which swings open and closed around its hinge when its knob is used. The gizmo can turn or move
// it too, and the knob always goes with it.
class Door
{
public:
    // Refers to both objects, which must outlive it and have the hinge as their pivot. The door starts closed, as
    // the model file puts it.
    Door(SceneObject& panel, SceneObject& knob);

    // The door itself, without its knob and frame.
    [[nodiscard]] const SceneObject& panel() const;

    // Whether the object is its knob.
    [[nodiscard]] bool has_knob(const SceneObject& object) const;

    // Opens it when it is closed, and closes it when it is open, from wherever it is, such as halfway through
    // swinging or where the gizmo left it.
    void use();

    // Swings it on by elapsed, and puts the knob on it. While held, such as while the gizmo drags it, it stops
    // swinging.
    void update(std::chrono::duration<float> elapsed, bool held);

private:
    // How far it is turned around the up axis, in radians: 0 when closed, and below 0 when open.
    [[nodiscard]] float angle() const;

    SceneObject& m_panel;
    SceneObject& m_knob;

    // Its angle while it swings.
    std::optional<Tween<float>> m_swing;
};
