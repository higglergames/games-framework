#include "camera_move.hpp"

#include "math/constants.hpp"
#include "math/functions.hpp"

namespace
{
    constexpr float QUARTER_TURN = math::pi / 2.0f;

    // How close to straight above or below the target, in radians, counts as that.
    constexpr float VERTICAL_TOLERANCE = 0.001f;
}

CameraMove::CameraMove(const camera_pose& from, const camera_pose& to, const settings& settings)
    : m_from(from)
    , m_to(to)
    , m_from_orbit(orbit_of(from))
    , m_to_orbit(orbit_of(to))
    , m_progress(0.0f, 1.0f, settings)
{
    // From straight above, it comes down on the side it ends on, without turning, and the other way round.
    if (is_vertical(m_from_orbit))
    {
        m_from_orbit.yaw = m_to_orbit.yaw;
    }
    else if (is_vertical(m_to_orbit))
    {
        m_to_orbit.yaw = m_from_orbit.yaw;
    }

    // The shorter way round, at most half a turn.
    m_to_orbit.yaw = m_from_orbit.yaw + std::remainder(m_to_orbit.yaw - m_from_orbit.yaw, 2.0f * math::pi);
}

void CameraMove::update(const std::chrono::duration<float> elapsed)
{
    m_progress.update(elapsed);
}

void CameraMove::restart()
{
    m_progress.restart();
}

void CameraMove::finish()
{
    m_progress.finish();
}

bool CameraMove::finished() const
{
    return m_progress.finished();
}

camera_pose CameraMove::pose() const
{
    // Exactly, without the rounding of the angles.
    if (finished())
    {
        return m_to;
    }

    const float amount = m_progress.value();

    const float yaw = Blend::between(m_from_orbit.yaw, m_to_orbit.yaw, amount);

    // An easing that overshoots doesn't take it over the top, where the view would flip.
    const float pitch = std::clamp(Blend::between(m_from_orbit.pitch, m_to_orbit.pitch, amount), -QUARTER_TURN, QUARTER_TURN);

    // By the same share each moment, so closing in looks as fast near the target as far away, and never gets to it.
    const float distance = m_from_orbit.distance * std::pow(m_to_orbit.distance / m_from_orbit.distance, amount);

    const float      horizontal = distance * math::cos(pitch);
    const core::vec3 target     = Blend::between(m_from.target, m_to.target, amount);

    return
    {
        .position = target + core::vec3 { horizontal * math::sin(yaw), distance * math::sin(pitch), horizontal * math::cos(yaw) },
        .target   = target
    };
}

CameraMove::orbit CameraMove::orbit_of(const camera_pose& pose)
{
    const auto offset   = pose.position - pose.target;
    const auto distance = offset.length();

    assert(std::isfinite(distance) && distance > 0.0f && "a camera is away from what it looks at");

    return
    {
        .yaw      = std::atan2(offset.x, offset.z),
        .pitch    = std::atan2(offset.y, std::hypot(offset.x, offset.z)),
        .distance = distance
    };
}

bool CameraMove::is_vertical(const orbit& orbit)
{
    return std::abs(orbit.pitch) > QUARTER_TURN - VERTICAL_TOLERANCE;
}
