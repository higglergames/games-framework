#pragma once

// How an animation speeds up and slows down: a curve from 0 at its start to 1 at its end. In eases start slowly,
// Out eases end slowly, and InOut eases do both. Back overshoots a little past the end and settles back, Elastic
// springs around it, and Bounce bounces into it.
enum class Easing
{
    Linear,

    // Gentle at both ends, as GLSL's smoothstep.
    Smoothstep,

    SineIn,
    SineOut,
    SineInOut,

    QuadIn,
    QuadOut,
    QuadInOut,

    CubicIn,
    CubicOut,
    CubicInOut,

    BackIn,
    BackOut,
    BackInOut,

    ElasticOut,

    BounceOut
};

class Ease
{
public:
    Ease() = delete;

    // Where the curve is at t, which goes from 0 at the start to 1 at the end and is clamped to that, with NaN as
    // 0. It gives 0 at the start and 1 at the end, and may go past them on the way for Back and Elastic.
    [[nodiscard]] static float apply(Easing easing, float t);

    // Its name in files, in lower case with underscores, such as "sine_in_out".
    [[nodiscard]] static std::string_view name(Easing easing);

    // The easing with the name, or nothing if there is none.
    [[nodiscard]] static std::optional<Easing> from_name(std::string_view name);

private:
    [[nodiscard]] static float bounce_out(float t);
};
