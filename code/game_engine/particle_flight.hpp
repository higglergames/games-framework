#pragma once

#include "air_motion.hpp"

// What ParticleSystem and SpriteParticleSystem share, over their kind of vector: starting pieces at a rate or in
// bursts, flying them through the air, ageing them, fading them out and taking them away. Look is what each
// system keeps of a piece's own, such as the object or sprite it shows. Each system adds how its pieces look,
// how they land, and how they are drawn.
//
// The functions that start or move pieces take two callables from the system: next_look(), which gives the next
// piece's Look, and land(particle&), which is called after each move of a piece in the air, to bring it to rest
// if it reached the floor.
template <typename Vector, typename Look>
class ParticleFlight
{
public:
    struct settings
    {
        // Where pieces start: anywhere in a box this size around the system's position. Zero starts them all at
        // one point, as for a burst.
        Vector spread { };

        // Each piece's starting velocity, picked between these on each axis, in the system's units a second.
        Vector velocity_minimum { };
        Vector velocity_maximum { };

        // How fast pieces turn, in radians a second, picked between these.
        float spin_minimum { };
        float spin_maximum { };

        // How much of its speed a piece loses to the air each second: 0 for none, more for light pieces that
        // flutter down. A piece falls no faster than gravity / drag. Worked out exactly, so pieces fly the same
        // at any frame rate.
        float drag { };

        // How many pieces start each second without emit(), as for falling snow. 0 for none, as is one that isn't
        // a finite number.
        float rate { };

        // The most pieces there can be at once. When a new one would go past it, the oldest is taken away, so a
        // system that starts pieces at a rate and never ends them, such as one without a floor or a lifetime,
        // keeps to this many rather than growing without end.
        std::size_t maximum_count { 10'000 };

        // How long a piece lasts from when it starts, and from when it lands, in seconds. It fades out over the
        // last fade_time of either, and is taken away at the end.
        float lifetime  { std::numeric_limits<float>::infinity() };
        float rest_time { std::numeric_limits<float>::infinity() };
        float fade_time { 0.5f };
    };

    struct particle
    {
        Look look;

        Vector position;
        Vector velocity;

        // How far it has turned, and how fast it turns, in radians a second.
        float angle { };
        float spin  { };

        // Seconds since it started, and since it landed.
        float age      { };
        float rest_age { };

        bool resting { };
    };

    // The same seed flies the pieces the same way.
    ParticleFlight(settings settings, const std::uint32_t seed)
        : m_settings(std::move(settings))
        , m_random(seed)
    {
    }

    [[nodiscard]] const settings& flight_settings() const
    {
        return m_settings;
    }

    // The centre of the box pieces start in.
    void set_position(const Vector& position)
    {
        m_position = position;
    }

    // Starts count pieces at once, taking the oldest away past maximum_count. None for a count of 0 or less.
    template <typename NextLook>
    void emit(const int count, NextLook&& next_look)
    {
        if (count > 0)
        {
            start(static_cast<std::size_t>(count), next_look);
        }
    }

    // Takes every piece away.
    void clear()
    {
        m_particles.clear();
        m_due = 0.0f;
    }

    // Moves, lands and ages the pieces, speeding them up by acceleration, such as gravity, takes away the ones
    // whose life is over, and starts new ones at the rate.
    template <typename NextLook, typename Land>
    void update(const float seconds, const Vector& acceleration, NextLook&& next_look, Land&& land)
    {
        for (particle& particle : m_particles)
        {
            fly(particle, seconds, acceleration, land);
        }

        std::erase_if(m_particles, [this](const particle& particle)
        {
            return particle.age >= m_settings.lifetime || particle.rest_age >= m_settings.rest_time;
        });

        const float due_before = m_due;

        m_due += m_settings.rate * seconds;

        // A rate that isn't a finite number, or is below 0, starts none, rather than reaching the cast below,
        // which is undefined for those.
        if (!std::isfinite(m_due) || m_due < 0.0f)
        {
            m_due = 0.0f;
        }

        const float due = std::floor(m_due);

        m_due -= due;

        // More than the most there can be would only replace each other: the earliest due make way.
        const auto  starting = static_cast<std::size_t>(std::min(due, static_cast<float>(m_settings.maximum_count)));
        const float skipped  = due - static_cast<float>(starting);

        start(starting, next_look);

        // Each piece starts when the rate made it due during the frame, rather than all at its end, so a long
        // frame doesn't throw them out in a clump. Each has flown since. They are the last ones, just started.
        for (std::size_t index = 0; index < starting; ++index)
        {
            const float due_at = (skipped + static_cast<float>(index) + 1.0f - due_before) / m_settings.rate;

            fly(m_particles[m_particles.size() - starting + index], std::clamp(seconds - due_at, 0.0f, seconds), acceleration, land);
        }
    }

    [[nodiscard]] std::size_t count() const
    {
        return m_particles.size();
    }

    // Oldest first.
    [[nodiscard]] const std::vector<particle>& particles() const
    {
        return m_particles;
    }

    // How much the piece shows, from 1 until it starts fading out down to 0 at the end of its life.
    [[nodiscard]] float visibility(const particle& particle) const
    {
        if (m_settings.fade_time <= 0.0f)
        {
            return 1.0f;
        }

        // Whichever ends first, its life or its rest. An endless one never fades.
        const float left = std::min(m_settings.lifetime - particle.age, m_settings.rest_time - particle.rest_age);

        return std::clamp(left / m_settings.fade_time, 0.0f, 1.0f);
    }

    // A random number between the two, from the system's seed, for the systems' own picks, such as a piece's size.
    [[nodiscard]] float between(const float minimum, const float maximum)
    {
        return minimum + (maximum - minimum) * std::uniform_real_distribution<float> { 0.0f, 1.0f }(m_random);
    }

private:
    // Picked between the two on each axis.
    [[nodiscard]] Vector between(const Vector& minimum, const Vector& maximum)
    {
        Vector result = minimum;

        result.x = between(minimum.x, maximum.x);
        result.y = between(minimum.y, maximum.y);

        if constexpr (requires { result.z; })
        {
            result.z = between(minimum.z, maximum.z);
        }

        return result;
    }

    // Starts count pieces, at most maximum_count, taking the oldest away to make room.
    template <typename NextLook>
    void start(const std::size_t count, NextLook& next_look)
    {
        const std::size_t starting = std::min(count, m_settings.maximum_count);

        // The oldest, at the front, make way for the new ones.
        if (const std::size_t total = m_particles.size() + starting; total > m_settings.maximum_count)
        {
            m_particles.erase(m_particles.begin(), m_particles.begin() + static_cast<std::ptrdiff_t>(total - m_settings.maximum_count));
        }

        for (std::size_t index = 0; index < starting; ++index)
        {
            const Vector offset   = between(m_settings.spread * -0.5f, m_settings.spread * 0.5f);
            const Vector velocity = between(m_settings.velocity_minimum, m_settings.velocity_maximum);
            const float  angle    = between(0.0f, 2.0f * std::numbers::pi_v<float>);
            const float  spin     = between(m_settings.spin_minimum, m_settings.spin_maximum);

            m_particles.push_back({ .look = next_look(), .position = m_position + offset, .velocity = velocity, .angle = angle, .spin = spin });
        }
    }

    // Ages the piece by seconds, and moves it through the air, letting land bring it to rest.
    template <typename Land>
    void fly(particle& particle, const float seconds, const Vector& acceleration, Land& land) const
    {
        particle.age += seconds;

        if (particle.resting)
        {
            particle.rest_age += seconds;

            return;
        }

        const auto motion = air_motion<Vector>::over(particle.velocity, acceleration, m_settings.drag, seconds);

        particle.position  = particle.position + motion.offset;
        particle.velocity  = motion.velocity;
        particle.angle    += particle.spin * seconds;

        land(particle);
    }

    settings     m_settings;
    std::mt19937 m_random;

    Vector m_position { };

    std::vector<particle> m_particles;

    // The part of a piece the rate has made due but not yet started, so slow rates still start pieces.
    float m_due { };
};
