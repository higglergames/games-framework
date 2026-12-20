#version 460 core
#extension GL_GOOGLE_include_directive : require

#include "srgb.glsl"

layout(location = 0) in vec2 in_texture_coordinate;

layout(std140, binding = SPLASH_BLOCK) uniform Splash
{
    vec4 rectangle;

    // In linear color, with how opaque it is.
    vec4 color;

    // Whether to multiply the color by the logo's.
    int textured;
} splash;

// The logo, in sRGB, which the texture turns into linear color when it is read.
layout(binding = SPLASH_LOGO_UNIT) uniform sampler2D logo;

layout(location = 0) out vec4 out_color;

void main()
{
    vec4 color = splash.color;

    if (splash.textured != 0)
    {
        color *= texture(logo, in_texture_coordinate);
    }

    // In sRGB, for blending in sRGB.
    out_color = vec4(linear_to_srgb(color.rgb), color.a);
}
