#pragma once

#include "easing.hpp"
#include "interpolation.hpp"

// A value that moves from one value to another over a time, along an easing curve, such as an opacity fading,
// a panel sliding in or a color changing. Move it on with update() every frame, by the time the frame took, and
// read value().
template <Interpolable T>
class Tween
{
public:
    struct settings
    {
        // How long the move takes, after the delay. Zero, or less, jumps straight to the end.
        std::chrono::duration<float> duration { 0.25f };

        Easing easing { Easing::Smoothstep };

        // How long it waits at the start before moving. Less than zero counts as zero.
        std::chrono::duration<float> delay { };
    };

    // Moves from from to to.
    Tween(const T& from, const T& to, const settings& settings)
        : m_settings(checked(settings))
        , m_from(from)
        , m_to(to)
        , m_value(from)
    {
        update(std::chrono::duration<float>::zero());
    }

    // Moves it on by the time that has passed since the last update. A time below zero moves it back, but not
    // before its start, and one that isn't a number doesn't move it.
    void update(const std::chrono::duration<float> elapsed)
    {
        // No further than the end, so it doesn't grow for as long as the game runs.
        if (std::isfinite(elapsed.count()))
        {
            m_elapsed = std::clamp(m_elapsed + elapsed, std::chrono::duration<float>::zero(), m_settings.delay + m_settings.duration);
        }

        // At the end it holds to exactly, which blending to 1 can miss by a rounding.
        const float through = progress();

        m_value = through >= 1.0f ? m_to : Blend::between(m_from, m_to, Ease::apply(m_settings.easing, through));
    }

    // Starts again from the beginning.
    void restart()
    {
        m_elapsed = { };
        update(std::chrono::duration<float>::zero());
    }

    // Starts again from where it is now towards a new end, such as a button growing back when the mouse leaves
    // halfway through it growing. It waits for the delay again first.
    void retarget(const T& to)
    {
        m_from = m_value;
        m_to   = to;

        restart();
    }

    // Jumps to the end.
    void finish()
    {
        m_elapsed = m_settings.delay + m_settings.duration;
        update(std::chrono::duration<float>::zero());
    }

    [[nodiscard]] const T& value() const
    {
        return m_value;
    }

    [[nodiscard]] const T& from() const
    {
        return m_from;
    }

    [[nodiscard]] const T& to() const
    {
        return m_to;
    }

    // How far through its time it is, from 0 to 1, before easing.
    [[nodiscard]] float progress() const
    {
        // Exactly 1 at the end, as taking the delay off again can round to just under the duration.
        if (finished())
        {
            return 1.0f;
        }

        // Still waiting for the delay, with no duration to divide by.
        if (m_settings.duration.count() <= 0.0f)
        {
            return 0.0f;
        }

        return std::clamp((m_elapsed - m_settings.delay) / m_settings.duration, 0.0f, 1.0f);
    }

    // Whether it has got to the end, where progress() is 1 and value() is exactly to().
    [[nodiscard]] bool finished() const
    {
        return m_elapsed >= m_settings.delay + m_settings.duration;
    }

private:
    // The settings with a duration and a delay below zero made zero.
    [[nodiscard]] static settings checked(settings settings)
    {
        settings.duration = std::max(settings.duration, std::chrono::duration<float>::zero());
        settings.delay    = std::max(settings.delay, std::chrono::duration<float>::zero());

        return settings;
    }

    settings m_settings;

    T m_from;
    T m_to;
    T m_value;

    std::chrono::duration<float> m_elapsed { };
};
