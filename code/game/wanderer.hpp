#pragma once

#include "model.hpp"
#include "scene_object.hpp"

#include "behaviour/behaviour_tree.hpp"

// A small round character that lives in the house's yard, run by a behaviour tree: it walks from spot to spot
// around the house, waits a moment at each, now and then looks around, and runs from the mouse when it comes
// close. Running wears it out: after it runs it has to rest before it runs again, standing still while the mouse
// is close, and if it can't get away within a few seconds it gives up.
//
//     Wanderer (reactive Selector)
//         Run from the mouse (Sequence)
//             The mouse is close (condition)
//             Rest after running (Cooldown)
//                 Give up running (Timeout)
//                     Run away
//         Too tired to run (reactive Sequence)
//             The mouse is close (condition)
//             Catch its breath
//         Patrol (Sequence)
//             Walk to (followed by the spot's name, such as "the right side")
//             Wait
//             Sometimes (ForceSuccess)
//                 Not too often (Cooldown)
//                     Look around
//             Pick the next spot
class Wanderer
{
public:
    // Its shape: a round body with two eyes on the side it faces, standing on the ground at the origin.
    [[nodiscard]] static Model model();

    // Moves object, the wanderer's model placed in the scene, which must outlive it. It starts at the front door.
    explicit Wanderer(SceneObject& object);

    // Holds the tree, which its nodes refer back to: it can't be copied or moved.
    Wanderer(const Wanderer&)            = delete;
    Wanderer& operator=(const Wanderer&) = delete;

    [[nodiscard]] const SceneObject& object() const;

    // Where the mouse points on the ground, which it runs from when it comes close, or nothing when the mouse is
    // elsewhere, such as over the interface.
    void set_threat(const std::optional<core::vec3>& point);

    // Runs the tree a step, elapsed after the last update. While held, such as while the gizmo drags it, the tree
    // is stopped and starts again from the beginning once it is let go. It then stands upright at once, facing the
    // way it was turned. When lifted off the ground, it falls back, and when left outside the yard or in the house,
    // it walks back to where it can stand first.
    void update(std::chrono::duration<float> elapsed, bool held);

    // What it is doing, as the names of the running nodes from the top of the tree down, such as
    // "Patrol » Walk to the right side", for the status text.
    [[nodiscard]] std::string activity() const;

private:
    // The tree's actions, which move it.
    class WalkToSpot;
    class RunAway;
    class LookAround;

    // Turns it towards the direction heading, in radians around the y axis from +z, by no more than the turn
    // speed allows in elapsed seconds.
    void turn_towards(float heading, float elapsed);

    // Moves it on the ground, by offset, keeping it in the yard and out of the house, and turns it to face
    // the way it goes.
    void walk(const core::vec3& offset, float elapsed);

    // Whether the mouse, as the blackboard has it, is close enough to run from.
    [[nodiscard]] bool threatened(const behaviour::Blackboard& blackboard) const;

    // Where it stands on the ground: its position without the height of its centre.
    [[nodiscard]] core::vec3 feet() const;

    // Places it with its feet at point, facing m_heading.
    void place(const core::vec3& point) const;

    SceneObject& m_object;

    // How high its centre is above its feet.
    float m_centre_height { };

    // The way it faces, in radians around the y axis from +z.
    float m_heading { };

    bool m_held { };

    // Whether it is walking back from where the gizmo left it, outside the yard or in the house.
    bool m_walking_back { };

    behaviour::Tree m_tree;

    // The last activity, kept for the moments between one run of the tree finishing and the next starting.
    mutable std::string m_last_activity;
};
