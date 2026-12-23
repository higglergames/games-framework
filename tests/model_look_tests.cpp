#include "model_look_tests.hpp"

#include "model_look.hpp"

namespace
{
    constexpr material SURFACE { .diffuse = { 0.5f, 0.25f, 1.0f }, .specular = { 1.0f, 1.0f, 1.0f }, .shininess = 32.0f, .opacity = 0.5f };
}

void add_model_look_tests(TestSuite& suite)
{
    suite.add("a look of { } changes nothing", []
    {
        const material result = model_look { }.applied_to(SURFACE);

        check_equal(result.diffuse.r, SURFACE.diffuse.r, "red");
        check_equal(result.diffuse.g, SURFACE.diffuse.g, "green");
        check_equal(result.diffuse.b, SURFACE.diffuse.b, "blue");
        check_equal(result.opacity, SURFACE.opacity, "opacity");
    });

    suite.add("the tint is blended over the color, then brightened", []
    {
        const material result = model_look { .tint = { 1.0f, 0.75f, 0.0f }, .tint_amount = 0.5f, .brightness = 2.0f }.applied_to(SURFACE);

        check_equal(result.diffuse.r, 1.5f, "red");
        check_equal(result.diffuse.g, 1.0f, "green");
        check_equal(result.diffuse.b, 1.0f, "blue");
    });

    suite.add("the opacity multiplies the surface's own", []
    {
        check_equal(model_look { .opacity = 0.5f }.applied_to(SURFACE).opacity, 0.25f, "half of a half");
    });

    suite.add("a solid surface fading out is see-through", []
    {
        check(!model_look { }.applied_to({ }).is_see_through(), "solid without a look");
        check(model_look { .opacity = 0.9f }.applied_to({ }).is_see_through(), "see-through once it fades");
    });
}
