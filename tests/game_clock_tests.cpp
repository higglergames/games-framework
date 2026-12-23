#include "game_clock_tests.hpp"

#include "game_clock.hpp"

namespace
{
    using seconds = std::chrono::duration<float>;

    constexpr seconds FRAME { 0.25f };
}

void add_game_clock_tests(TestSuite& suite)
{
    suite.add("the game's time is the time that passes, until it is changed", []
    {
        GameClock clock;

        check_equal(clock.advance(FRAME).count(), 0.25f, "a frame");

        clock.speed_up();
        check_equal(clock.speed(), 1.0f, "no faster than usual");
    });

    suite.add("the game slows down by halves, and back", []
    {
        GameClock clock;

        clock.slow_down();
        check_equal(clock.advance(FRAME).count(), 0.125f, "half speed");

        for (int press = 0; press < 10; ++press)
        {
            clock.slow_down();
        }

        check_equal(clock.speed(), GameClock::SLOWEST, "the slowest");

        for (int press = 0; press < 4; ++press)
        {
            clock.speed_up();
        }

        check_equal(clock.advance(FRAME).count(), 0.25f, "the usual speed again");
    });

    suite.add("a paused game moves only by steps", []
    {
        GameClock clock;

        clock.toggle_pause();
        check_equal(clock.advance(FRAME).count(), 0.0f, "paused");

        clock.step();
        check_equal(clock.advance(FRAME).count(), GameClock::STEP.count(), "a step");
        check_equal(clock.advance(FRAME).count(), 0.0f, "after the step");

        clock.slow_down();
        clock.step();
        check_equal(clock.advance(FRAME).count(), GameClock::STEP.count() * 0.5f, "a step at half speed");

        clock.toggle_pause();
        check_equal(clock.advance(FRAME).count(), 0.125f, "going on at the speed it had");
    });

    suite.add("a step pauses a game that runs", []
    {
        GameClock clock;

        clock.step();
        check(clock.paused(), "paused");
        check_equal(clock.advance(FRAME).count(), GameClock::STEP.count(), "the step");
        check_equal(clock.advance(FRAME).count(), 0.0f, "after it");
    });
}
