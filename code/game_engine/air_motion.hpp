#pragma once

// How far a piece flying through the air moves over a time, and how fast it goes after it, worked out exactly
// rather than in steps, so the particle systems fly their pieces the same way at any frame rate. The piece speeds
// up by a constant acceleration, such as gravity, and the air takes drag of its speed away each second.
template <typename Vector>
struct air_motion
{
    // Over seconds, from velocity. A drag of 0, below it or that isn't a number is none.
    [[nodiscard]] static air_motion over(const Vector& velocity, const Vector& acceleration, const float drag, const float seconds)
    {
        if (!(drag > 0.0f))
        {
            return { .offset = velocity * seconds + acceleration * (0.5f * seconds * seconds), .velocity = velocity + acceleration * seconds };
        }

        // The velocity eases from where it is towards the one where drag and acceleration balance. That one is huge for
        // a small drag, so it isn't worked out: what is left after subtracting two such numbers is only rounding. The
        // factors are in double, as a float has too few digits for them.
        const double through = static_cast<double>(drag) * seconds;
        const double lost    = -std::expm1(-through);

        // How far a speed of 1 at the start carries, and how fast an acceleration of 1 makes it.
        const double from_velocity = lost / drag;

        // How far an acceleration of 1 carries. Next to no drag, it is the first two terms of its series.
        const double from_acceleration = through < 1e-4 ? static_cast<double>(seconds) * seconds * (0.5 - through / 6.0) : (seconds - from_velocity) / drag;

        const auto kept                = static_cast<float>(1.0 - lost);
        const auto velocity_factor     = static_cast<float>(from_velocity);
        const auto acceleration_factor = static_cast<float>(from_acceleration);

        return { .offset = velocity * velocity_factor + acceleration * acceleration_factor, .velocity = velocity * kept + acceleration * velocity_factor };
    }

    Vector offset;
    Vector velocity;
};
