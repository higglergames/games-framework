#include "shake.hpp"

#include "math/constants.hpp"
#include "math/functions.hpp"

Shake::Shake(const settings& settings)
    : m_settings(settings)
    , m_elapsed(settings.duration)
{
    assert(settings.duration.count() > 0.0f && "a shake needs a duration above zero");
    assert(settings.speed > 0.0f && "a shake needs a speed above 0");
}

void Shake::restart()
{
    m_elapsed = { };
}

void Shake::update(const std::chrono::duration<float> elapsed)
{
    assert(elapsed.count() >= 0.0f && "a shake can't go back in time");

    m_elapsed = std::min(m_elapsed + elapsed, m_settings.duration);
}

float Shake::offset() const
{
    if (finished())
    {
        return 0.0f;
    }

    const auto left = 1.0f - m_elapsed / m_settings.duration;

    return math::sin(m_elapsed.count() * m_settings.speed * 2.0f * math::pi) * m_settings.distance * left;
}

bool Shake::finished() const
{
    return m_elapsed >= m_settings.duration;
}
