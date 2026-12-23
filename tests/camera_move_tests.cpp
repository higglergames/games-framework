#include "camera_move_tests.hpp"

#include "camera_move.hpp"

namespace
{
    using seconds = std::chrono::duration<float>;

    // Halfway through the time is halfway through the move.
    constexpr CameraMove::settings SETTINGS { .duration = seconds { 1.0f }, .easing = Easing::Linear };

    constexpr seconds HALF { 0.5f };

    constexpr math::vec3 ORIGIN { 0.0f, 0.0f, 0.0f };

    void check_near(const math::vec3& actual, const math::vec3& expected, const std::string_view what)
    {
        check((actual - expected).length() < 0.001f, std::format("{}: {} {} {}", what, actual.x, actual.y, actual.z));
    }

    // Where a move between the two places, looking at the origin, is halfway.
    [[nodiscard]] math::vec3 halfway(const math::vec3& from, const math::vec3& to)
    {
        CameraMove move { { from, ORIGIN }, { to, ORIGIN }, SETTINGS };
        move.update(HALF);

        return move.pose().position;
    }
}

void add_camera_move_tests(TestSuite& suite)
{
    suite.add("a camera's move starts at one pose and ends exactly at the other", []
    {
        constexpr camera_pose FROM { { 3.0f, 1.0f, 4.0f }, { 0.0f, 0.5f, 0.3f } };
        constexpr camera_pose TO   { { 0.0f, 9.04f, 6.63f }, { 0.0f, 0.0f, -0.85f } };

        CameraMove move { FROM, TO, SETTINGS };

        check(!move.finished(), "not over when made");
        check_near(move.pose().position, FROM.position, "the first place");
        check_near(move.pose().target, FROM.target, "the first target");

        move.update(HALF);
        check_near(move.pose().target, (FROM.target + TO.target) * 0.5f, "the target halfway");

        move.update(seconds { 5.0f });
        check(move.finished(), "over");
        check(move.pose().position.x == TO.position.x && move.pose().position.y == TO.position.y && move.pose().position.z == TO.position.z, "exactly the second place");
        check(move.pose().target.y == TO.target.y && move.pose().target.z == TO.target.z, "exactly the second target");

        move.restart();
        check(!move.finished(), "not over once started again");
        check_near(move.pose().position, FROM.position, "the first place again");

        move.finish();
        check(move.finished(), "over once finished");
    });

    suite.add("it turns around what it looks at, keeping its distance", []
    {
        const float side = 10.0f * std::sqrt(0.5f);

        check_near(halfway({ 0.0f, 0.0f, 10.0f }, { 10.0f, 0.0f, 0.0f }), { side, 0.0f, side }, "a quarter turn");
        check_near(halfway({ 0.0f, 0.0f, 10.0f }, { 0.0f, 10.0f, 0.0f }), { 0.0f, side, side }, "up to straight above");
        check_near(halfway({ 0.0f, 10.0f, 0.0f }, { 10.0f, 0.0f, 0.0f }), { side, side, 0.0f }, "down from straight above, without turning");
        check_near(halfway({ 0.0f, 10.0f, 0.0f }, { 0.0f, 2.5f, 0.0f }), { 0.0f, 5.0f, 0.0f }, "closer, by the same share each moment");
    });

    suite.add("it turns the shorter way round", []
    {
        // Behind the target, a little to each side, where the angle jumps from half a turn to minus half.
        check_near(halfway({ 1.0f, 0.0f, -10.0f }, { -1.0f, 0.0f, -10.0f }), { 0.0f, 0.0f, -std::sqrt(101.0f) }, "past the back");
        check_near(halfway({ -1.0f, 0.0f, -10.0f }, { 1.0f, 0.0f, -10.0f }), { 0.0f, 0.0f, -std::sqrt(101.0f) }, "and the other way");
    });

    suite.add("an easing that overshoots doesn't take it over the top", []
    {
        CameraMove move { { { 0.0f, 0.0f, 10.0f }, ORIGIN }, { { 0.0f, 9.9f, 1.0f }, ORIGIN }, { .duration = seconds { 1.0f }, .easing = Easing::BackOut } };

        for (int step = 0; step < 99; ++step)
        {
            move.update(seconds { 0.01f });

            check(move.pose().position.z > -0.001f, "on its side of the target");
        }
    });
}
