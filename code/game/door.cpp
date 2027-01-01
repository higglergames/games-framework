#include "door.hpp"

#include "mathematics/mat4.hpp"

namespace
{
    // Outward, a little past square to the wall.
    constexpr float OPEN_ANGLE = -100.0f * math::pi / 180.0f;

    constexpr Tween<float>::settings SWING { .duration = std::chrono::duration<float> { 0.8f }, .easing = Easing::CubicInOut };
}

Door::Door(SceneObject& panel, SceneObject& knob)
    : m_panel(panel)
    , m_knob(knob)
{
}

const SceneObject& Door::panel() const
{
    return m_panel;
}

bool Door::has_knob(const SceneObject& object) const
{
    return &m_knob == &object;
}

void Door::use()
{
    const float now = angle();

    // While it swings, back to where it came from. Otherwise whichever of open and closed it is further from.
    const bool opens = m_swing ? m_swing->to() == 0.0f : std::abs(now) < std::abs(now - OPEN_ANGLE);

    m_swing.emplace(now, opens ? OPEN_ANGLE : 0.0f, SWING);
}

void Door::update(const std::chrono::duration<float> elapsed, const bool held)
{
    if (held)
    {
        m_swing.reset();
    }

    if (m_swing)
    {
        m_swing->update(elapsed);
        m_panel.set_rotation(math::mat4::rotation_y(m_swing->value()));

        if (m_swing->finished())
        {
            m_swing.reset();
        }
    }

    // They turn around the same hinge, so the same place and turn keep the knob on the door.
    m_knob.set_position(m_panel.position());
    m_knob.set_rotation(m_panel.rotation());
}

float Door::angle() const
{
    // Where the turn takes the x axis, seen from above.
    const core::vec3 along = m_panel.rotation().transform_direction({ 1.0f, 0.0f, 0.0f });

    return std::atan2(-along.z, along.x);
}
