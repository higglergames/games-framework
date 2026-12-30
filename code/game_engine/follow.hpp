#pragma once

#include "interpolation.hpp"

// Moves a value towards a target that can change at any moment, such as a piece sliding after the mouse or a camera
// behind the player: fast while it is far away, and slower as it gets near. For a move between two fixed values in a
// set time, use Tween.
//
// speed is above 0, in shares per second: the value covers about two thirds of the way left in 1 / speed seconds, so
// 5 trails about 0.2 seconds behind a moving target. The movement is the same at any frame rate.
class Follow
{
public:
    Follow() = delete;

    // Where the value is after a frame that took elapsed, which can't be below 0. It never goes past the target.
    template <Interpolable T>
    [[nodiscard]] static T towards(const T& value, const T& target, const std::chrono::duration<float> elapsed, const float speed)
    {
        return Blend::between(value, target, part(elapsed, speed));
    }

    // The part of the way left that a frame covers, from 0 to 1, for values towards() can't blend itself, such as an
    // angle that turns the shorter way around.
    [[nodiscard]] static float part(const std::chrono::duration<float> elapsed, const float speed)
    {
        assert(elapsed.count() >= 0.0f);
        assert(speed > 0.0f);

        return 1.0f - std::exp(-speed * elapsed.count());
    }
};
