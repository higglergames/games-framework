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

        // The velocity eases from where it is towards the one where drag and acceleration balance.
        const float  kept     = std::exp(-drag * seconds);
        const Vector terminal = acceleration * (1.0f / drag);
        const Vector change   = velocity - terminal;

        return { .offset = terminal * seconds + change * ((1.0f - kept) / drag), .velocity = terminal + change * kept };
    }

    Vector offset;
    Vector velocity;
};
