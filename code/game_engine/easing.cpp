#include "easing.hpp"

#include "math/constants.hpp"
#include "math/functions.hpp"

namespace
{
    // How far Back eases overshoot: about 10%.
    constexpr float BACK_OVERSHOOT = 1.70158f;

    // For BackInOut, which overshoots at both ends by the same amount.
    constexpr float BACK_IN_OUT_OVERSHOOT = BACK_OVERSHOOT * 1.525f;

    // How fast ElasticOut swings: the sine turns this many radians for every 0.1 of t, so each swing takes 0.3
    // of the whole ease.
    constexpr float ELASTIC_FREQUENCY = 2.0f * math::pi / 3.0f;

    constexpr std::array<std::pair<Easing, std::string_view>, 16> NAMES
    {{
        { Easing::Linear,     "linear"       },
        { Easing::Smoothstep, "smoothstep"   },
        { Easing::SineIn,     "sine_in"      },
        { Easing::SineOut,    "sine_out"     },
        { Easing::SineInOut,  "sine_in_out"  },
        { Easing::QuadIn,     "quad_in"      },
        { Easing::QuadOut,    "quad_out"     },
        { Easing::QuadInOut,  "quad_in_out"  },
        { Easing::CubicIn,    "cubic_in"     },
        { Easing::CubicOut,   "cubic_out"    },
        { Easing::CubicInOut, "cubic_in_out" },
        { Easing::BackIn,     "back_in"      },
        { Easing::BackOut,    "back_out"     },
        { Easing::BackInOut,  "back_in_out"  },
        { Easing::ElasticOut, "elastic_out"  },
        { Easing::BounceOut,  "bounce_out"   }
    }};

    // A Bounce's arcs, from the classic Penner curve.
    constexpr float BOUNCE_SCALE   = 7.5625f;
    constexpr float BOUNCE_DIVISOR = 2.75f;
}

float Ease::apply(const Easing easing, const float t)
{
    // A time that isn't a number, such as from a tween whose duration isn't one, is the start: clamp would pass
    // it through, and every easing would then give NaN too.
    const auto x = std::isnan(t) ? 0.0f : std::clamp(t, 0.0f, 1.0f);

    switch (easing)
    {
        case Easing::Linear:     return x;
        case Easing::Smoothstep: return x * x * (3.0f - 2.0f * x);

        case Easing::SineIn:     return 1.0f - math::cos(x * math::pi / 2.0f);
        case Easing::SineOut:    return math::sin(x * math::pi / 2.0f);
        case Easing::SineInOut:  return (1.0f - math::cos(x * math::pi)) / 2.0f;

        case Easing::QuadIn:     return x * x;
        case Easing::QuadOut:    return 1.0f - (1.0f - x) * (1.0f - x);
        case Easing::QuadInOut:  return x < 0.5f ? 2.0f * x * x : 1.0f - std::pow(-2.0f * x + 2.0f, 2.0f) / 2.0f;

        case Easing::CubicIn:    return x * x * x;
        case Easing::CubicOut:   return 1.0f - std::pow(1.0f - x, 3.0f);
        case Easing::CubicInOut: return x < 0.5f ? 4.0f * x * x * x : 1.0f - std::pow(-2.0f * x + 2.0f, 3.0f) / 2.0f;

        case Easing::BackIn:
        {
            return (BACK_OVERSHOOT + 1.0f) * x * x * x - BACK_OVERSHOOT * x * x;
        }
        case Easing::BackOut:
        {
            const auto y = x - 1.0f;

            return 1.0f + (BACK_OVERSHOOT + 1.0f) * y * y * y + BACK_OVERSHOOT * y * y;
        }
        case Easing::BackInOut:
        {
            constexpr auto c = BACK_IN_OUT_OVERSHOOT;

            return x < 0.5f
                ? std::pow(2.0f * x, 2.0f) * ((c + 1.0f) * 2.0f * x - c) / 2.0f
                : (std::pow(2.0f * x - 2.0f, 2.0f) * ((c + 1.0f) * (2.0f * x - 2.0f) + c) + 2.0f) / 2.0f;
        }
        case Easing::ElasticOut:
        {
            if (x == 0.0f || x == 1.0f)
            {
                return x;
            }

            return std::pow(2.0f, -10.0f * x) * math::sin((x * 10.0f - 0.75f) * ELASTIC_FREQUENCY) + 1.0f;
        }
        case Easing::BounceOut:
            return bounce_out(x);
    }

    return x;
}

std::string_view Ease::name(const Easing easing)
{
    const auto found = std::ranges::find(NAMES, easing, &std::pair<Easing, std::string_view>::first);

    return found != NAMES.end() ? found->second : "linear";
}

std::optional<Easing> Ease::from_name(const std::string_view name)
{
    const auto found = std::ranges::find(NAMES, name, &std::pair<Easing, std::string_view>::second);

    return found != NAMES.end() ? std::optional { found->first } : std::nullopt;
}

float Ease::bounce_out(const float t)
{
    if (t < 1.0f / BOUNCE_DIVISOR)
    {
        return BOUNCE_SCALE * t * t;
    }

    if (t < 2.0f / BOUNCE_DIVISOR)
    {
        const auto x = t - 1.5f / BOUNCE_DIVISOR;
        return BOUNCE_SCALE * x * x + 0.75f;
    }

    if (t < 2.5f / BOUNCE_DIVISOR)
    {
        const auto x = t - 2.25f / BOUNCE_DIVISOR;
        return BOUNCE_SCALE * x * x + 0.9375f;
    }

    const auto x = t - 2.625f / BOUNCE_DIVISOR;
    return BOUNCE_SCALE * x * x + 0.984375f;
}
