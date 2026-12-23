#include "interface_transform_tests.hpp"

#include "interface_transform.hpp"
#include "math/constants.hpp"

namespace
{
    void check_near(const core::vec2& actual, const core::vec2& expected, const std::string_view what)
    {
        const bool same_place = std::abs(actual.x - expected.x) < 0.001f && std::abs(actual.y - expected.y) < 0.001f;

        check(same_place, std::format("{}: got ({}, {}), expected ({}, {})", what, actual.x, actual.y, expected.x, expected.y));
    }
}

void add_interface_transform_tests(TestSuite& suite)
{
    suite.add("a transform of { } keeps every point exactly", []
    {
        const core::vec2 moved = interface_transform { }.apply({ 12.3f, 45.6f });

        check(interface_transform { }.keeps_place(), "it keeps its place");
        check_equal(moved.x, 12.3f, "x");
        check_equal(moved.y, 45.6f, "y");
    });

    suite.add("fading alone keeps every point in place", []
    {
        check(interface_transform::around({ 100.3f, 50.7f }, 1.0f, 0.0f, 0.5f).keeps_place(), "faded to half");
    });

    suite.add("it scales and turns clockwise around the point", []
    {
        const interface_transform transform = interface_transform::around({ 100.0f, 50.0f }, 2.0f, math::pi / 2.0f, 1.0f);

        check_near(transform.apply({ 100.0f, 50.0f }), { 100.0f, 50.0f }, "the point itself");
        check_near(transform.apply({ 110.0f, 50.0f }), { 100.0f, 70.0f }, "right of it goes below it, twice as far");
    });

    suite.add("undoing gives the point back, through a transform in another", []
    {
        const interface_transform inner = interface_transform::around({ 30.0f, 40.0f }, 0.5f, 0.3f, 0.5f);
        const interface_transform outer = interface_transform::around({ 100.0f, 50.0f }, 1.5f, -1.0f, 0.5f);
        const interface_transform both  = inner.inside(outer);

        check_near(both.apply({ 7.0f, 9.0f }), outer.apply(inner.apply({ 7.0f, 9.0f })), "the inner one first");
        check_near(both.undo(both.apply({ 7.0f, 9.0f })).value(), { 7.0f, 9.0f }, "there and back");
        check_equal(both.opacity, 0.25f, "opacities multiply");
    });

    suite.add("nothing can be undone when it is scaled to nothing", []
    {
        check(!interface_transform::around({ 100.0f, 50.0f }, 0.0f, 0.0f, 1.0f).undo({ 100.0f, 50.0f }), "no point");
    });
}
