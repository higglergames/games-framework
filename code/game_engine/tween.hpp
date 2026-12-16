#pragma once

#include "core/rgb.hpp"
#include "easing.hpp"

// How a Tween finds the value part of the way between two others. Types with +, - and * by a float, such as float,
// core::vec2 and math::vec3, work as they are; others get a specialization, as core::rgb does below.
template <typename T>
class Interpolation
{
public:
    Interpolation() = delete;

    // from at 0 and to at 1. amount can go past them, for eases that overshoot.
    [[nodiscard]] static T between(const T& from, const T& to, const float amount)
    {
        return from + (to - from) * amount;
    }
};

template <>
class Interpolation<core::rgb>
{
public:
    Interpolation() = delete;

    [[nodiscard]] static core::rgb between(const core::rgb& from, const core::rgb& to, const float amount)
    {
        return
        {
            from.r + (to.r - from.r) * amount,
            from.g + (to.g - from.g) * amount,
            from.b + (to.b - from.b) * amount
        };
    }
};

// A value that moves from one value to another over a time, along an easing curve, such as an opacity fading,
// a panel sliding in or a color changing. Move it on with update() every frame, by the time the frame took, and
// read value().
template <typename T>
class Tween
{
public:
    struct settings
    {
        // How long the move takes, after the delay. Zero jumps straight to the end.
        std::chrono::duration<float> duration { 0.25f };

        Easing easing { Easing::Smoothstep };

        // How long it waits at the start before moving.
        std::chrono::duration<float> delay { };
    };

    // Moves from from to to.
    Tween(const T& from, const T& to, const settings& settings)
        : m_settings(settings)
        , m_from(from)
        , m_to(to)
        , m_value(from)
    {
        update(std::chrono::duration<float>::zero());
    }

    // Moves it on by the time that has passed since the last update.
    void update(const std::chrono::duration<float> elapsed)
    {
        // No further than the end, so it doesn't grow for as long as the game runs.
        m_elapsed  = std::min(m_elapsed + elapsed, m_settings.delay + m_settings.duration);
        m_value    = Interpolation<T>::between(m_from, m_to, Ease::apply(m_settings.easing, progress()));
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
        if (m_settings.duration.count() <= 0.0f)
        {
            return m_elapsed >= m_settings.delay ? 1.0f : 0.0f;
        }

        return std::clamp((m_elapsed - m_settings.delay) / m_settings.duration, 0.0f, 1.0f);
    }

    [[nodiscard]] bool finished() const
    {
        return m_elapsed >= m_settings.delay + m_settings.duration;
    }

private:
    settings m_settings;

    T m_from;
    T m_to;
    T m_value;

    std::chrono::duration<float> m_elapsed { };
};
