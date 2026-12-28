// Turns linear color into sRGB, as the sRGB framebuffer does, for shaders that write to a framebuffer with it
// turned off. The interface blends in sRGB, like art tools and browsers, so its see-through parts look as drawn.
vec3 linear_to_srgb(vec3 color)
{
    vec3 clamped = clamp(color, 0.0, 1.0);

    return mix(clamped * 12.92, 1.055 * pow(clamped, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), clamped));
}
