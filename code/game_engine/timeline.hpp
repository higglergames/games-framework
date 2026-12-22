#pragma once

#include "easing.hpp"
#include "interpolation.hpp"

// How a Timeline goes from key to key.
enum class TimelineCurve
{
    // In a straight line, turning sharply at each key.
    Linear,

    // Along a smooth curve through the keys (a Catmull-Rom spline, with the keys' times taken into account), so
    // it doesn't jerk at them, as a camera should move.
    Smooth
};

// Keys of a value at times, and the value at any time between them: a camera's position over a cinematic, a
// door's angle as it opens, a light's brightness flickering. Sample it with the time played so far.
template <Interpolable T>
class Timeline
{
public:
    struct key
    {
        // From the start of the timeline.
        std::chrono::duration<float> time { };

        T value { };

        // How it speeds up and slows down on the way to this key from the one before. Linear keeps an even
        // speed through the keys; an InOut ease comes to rest at each key, like a camera holding on a shot.
        Easing easing { Easing::Linear };
    };

    struct settings
    {
        TimelineCurve curve { TimelineCurve::Smooth };

        // Plays again from the first key after the last one. Make the last key the same as the first, and the
        // curve closes smoothly through them.
        bool loop { };
    };

    explicit Timeline(const settings& settings)
        : m_settings(settings)
    {
    }

    // Adds a key, kept in order of time. Keys at the same time stay in the order they were added, which makes a
    // jump from one value to the next. Throws if its time isn't finite, as it would have no place among the others.
    void add(const key& key)
    {
        if (!std::isfinite(key.time.count()))
        {
            throw std::runtime_error(std::format("A timeline can't have a key at the time {}", key.time.count()));
        }

        const auto after = std::ranges::upper_bound(m_keys, key.time, { }, &Timeline::key::time);

        m_keys.insert(after, key);
    }

    [[nodiscard]] std::span<const key> keys() const
    {
        return m_keys;
    }

    [[nodiscard]] const settings& timeline_settings() const
    {
        return m_settings;
    }

    // The last key's time, or 0 without keys.
    [[nodiscard]] std::chrono::duration<float> end() const
    {
        return m_keys.empty() ? std::chrono::duration<float> { } : m_keys.back().time;
    }

    // The time within one play, as sample plays it: when it loops, from the first key's time up to the last's,
    // however far past either end it is. Otherwise, or when the keys span no time, or the time isn't finite, the
    // time as it is.
    [[nodiscard]] std::chrono::duration<float> wrapped(const std::chrono::duration<float> time) const
    {
        if (!m_settings.loop || m_keys.empty() || !std::isfinite(time.count()))
        {
            return time;
        }

        const float first = m_keys.front().time.count();
        const float span  = m_keys.back().time.count() - first;

        if (span <= 0.0f)
        {
            return time;
        }

        float t = first + std::fmod(time.count() - first, span);

        if (t < first)
        {
            t += span;
        }

        return std::chrono::duration<float> { t };
    }

    // Whether it has played to the end, which it never does when it loops.
    [[nodiscard]] bool finished(const std::chrono::duration<float> time) const
    {
        return !m_settings.loop && time >= end();
    }

    // The value at the time. Before the first key it is the first key's value, and after the last it is the
    // last's, or it plays again when it loops. A time that isn't a number gives the first key's value, and so
    // does an infinite one when it loops. Throws if there are no keys.
    [[nodiscard]] T sample(const std::chrono::duration<float> time) const
    {
        if (m_keys.empty())
        {
            throw std::runtime_error("A timeline without keys has no value");
        }

        const float first = m_keys.front().time.count();
        const float last  = m_keys.back().time.count();

        float t = time.count();

        // A time that isn't a number, or an infinite one while looping, has no place on the timeline. It would
        // get past both ends below, and the search would then read past the last key.
        if (std::isnan(t) || (std::isinf(t) && m_settings.loop))
        {
            return m_keys.front().value;
        }

        t = wrapped(time).count();

        if (t <= first || m_keys.size() == 1)
        {
            return m_keys.front().value;
        }

        if (t >= last)
        {
            return m_keys.back().value;
        }

        // The keys either side of the time: to is the first one after it.
        const auto        after = std::ranges::upper_bound(m_keys, std::chrono::duration<float> { t }, { }, &Timeline::key::time);
        const std::size_t to    = static_cast<std::size_t>(after - m_keys.begin());
        const std::size_t from  = to - 1;

        const float length = m_keys[to].time.count() - m_keys[from].time.count();
        const float amount = Ease::apply(m_keys[to].easing, (t - m_keys[from].time.count()) / length);

        const T& start = m_keys[from].value;
        const T& stop  = m_keys[to].value;

        if (m_settings.curve == TimelineCurve::Linear)
        {
            return Blend::between(start, stop, amount);
        }

        // A cubic Hermite curve, with each key's tangent pointing from the key before it to the key after it, and
        // scaled by the keys' times so the speed carries on evenly through the key.
        const T start_tangent = values::scale(tangent(from), length);
        const T stop_tangent  = values::scale(tangent(to), length);

        const float s  = amount;
        const float s2 = s * s;
        const float s3 = s2 * s;

        const T start_part = values::add(values::scale(start, 2.0f * s3 - 3.0f * s2 + 1.0f), values::scale(start_tangent, s3 - 2.0f * s2 + s));
        const T stop_part  = values::add(values::scale(stop, 3.0f * s2 - 2.0f * s3), values::scale(stop_tangent, s3 - s2));

        return values::add(start_part, stop_part);
    }

private:
    // A key next to the one at index, offset of -1 or 1, with its time. Past the ends, the end key itself, or when
    // it loops, the keys from the other end, with the last key standing for the first, their times moved by
    // the loop's length.
    [[nodiscard]] std::pair<const T&, float> neighbour(const std::size_t index, const int offset) const
    {
        const std::size_t count = m_keys.size();

        if (m_settings.loop && count > 2)
        {
            const float span = m_keys.back().time.count() - m_keys.front().time.count();

            if (offset < 0 && index == 0)
            {
                return { m_keys[count - 2].value, m_keys[count - 2].time.count() - span };
            }

            if (offset > 0 && index == count - 1)
            {
                return { m_keys[1].value, m_keys[1].time.count() + span };
            }
        }

        const std::size_t other = offset < 0 ? (index == 0 ? 0 : index - 1) : std::min(index + 1, count - 1);

        return { m_keys[other].value, m_keys[other].time.count() };
    }

    // How fast the value changes at the key, per second. A neighbour at the key's own time makes a jump, which
    // the curve doesn't cross, so the key itself stands in for it: the tangent comes from the other side alone,
    // and the curve doesn't overshoot on the way to the jump.
    [[nodiscard]] T tangent(const std::size_t index) const
    {
        const T&    here      = m_keys[index].value;
        const float here_time = m_keys[index].time.count();

        const auto [before, before_time] = neighbour(index, -1);
        const auto [after, after_time]   = neighbour(index, 1);

        const bool jump_before = before_time >= here_time;
        const bool jump_after  = after_time <= here_time;

        const T& from = jump_before ? here : before;
        const T& to   = jump_after ? here : after;

        const float between = (jump_after ? here_time : after_time) - (jump_before ? here_time : before_time);

        return values::scale(values::subtract(to, from), between > 0.0f ? 1.0f / between : 0.0f);
    }

    // How the values are added, subtracted and scaled.
    using values = Interpolation<T>;

    settings         m_settings;
    std::vector<key> m_keys;
};
