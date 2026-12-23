#include "model_look.hpp"

material model_look::applied_to(const material& surface) const
{
    assert(tint_amount >= 0.0f && tint_amount <= 1.0f && "a look's tint amount goes from 0 to 1");
    assert(opacity >= 0.0f && opacity <= 1.0f && "a look's opacity goes from 0 to 1");
    assert(brightness >= 0.0f && "a look's brightness can't be below 0");
    assert(highlight >= 0.0f && "a look's highlight can't be below 0");

    const auto changed = [this](const float own, const float tinted) { return std::lerp(own, tinted, tint_amount) * brightness; };

    material result = surface;

    result.diffuse  = { changed(surface.diffuse.r, tint.r), changed(surface.diffuse.g, tint.g), changed(surface.diffuse.b, tint.b) };
    result.specular = { surface.specular.r * highlight, surface.specular.g * highlight, surface.specular.b * highlight };
    result.opacity *= opacity;

    return result;
}
