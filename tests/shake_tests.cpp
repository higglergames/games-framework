#include "shake_tests.hpp"

#include "shake.hpp"

namespace
{
    using seconds = std::chrono::duration<float>;

    // One swing there and back takes a quarter of a second, so there are 4.
    constexpr Shake::settings SETTINGS { .duration = seconds { 1.0f }, .distance = 2.0f, .speed = 4.0f };

    constexpr seconds QUARTER_SWING { 0.0625f };

    [[nodiscard]] bool is_near(const float actual, const float expected)
    {
        return std::abs(actual - expected) < 0.0001f;
    }
}

void add_shake_tests(TestSuite& suite)
{
    suite.add("a shake is still until it is started", []
    {
        Shake shake { SETTINGS };

        check(shake.finished(), "finished when made");
        check_equal(shake.offset(), 0.0f, "offset when made");

        shake.update(QUARTER_SWING);

        check_equal(shake.offset(), 0.0f, "offset after an update");
    });

    suite.add("it swings to one side, then to the other, each time less far", []
    {
        Shake shake { SETTINGS };
        shake.restart();

        check(!shake.finished(), "shaking once started");
        check_equal(shake.offset(), 0.0f, "starts from its place");

        shake.update(QUARTER_SWING);
        check(is_near(shake.offset(), 2.0f * (1.0f - 0.0625f)), "the first side");

        shake.update(2.0f * QUARTER_SWING);
        check(is_near(shake.offset(), -2.0f * (1.0f - 0.1875f)), "the other side");
    });

    suite.add("it ends at exactly 0, however long the last update", []
    {
        Shake shake { SETTINGS };
        shake.restart();
        shake.update(seconds { 5.0f });

        check(shake.finished(), "finished");
        check_equal(shake.offset(), 0.0f, "offset");
    });

    suite.add("restarting while it shakes starts from the beginning", []
    {
        Shake shake { SETTINGS };
        shake.restart();
        shake.update(5.0f * QUARTER_SWING);
        shake.restart();
        shake.update(QUARTER_SWING);

        check(is_near(shake.offset(), 2.0f * (1.0f - 0.0625f)), "the first side again");
    });

    suite.add("a distance below 0 starts to the other side", []
    {
        Shake shake { { .duration = SETTINGS.duration, .distance = -2.0f, .speed = SETTINGS.speed } };
        shake.restart();
        shake.update(QUARTER_SWING);

        check(shake.offset() < 0.0f, "the first side");
    });
}
