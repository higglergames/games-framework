#version 460 core
#extension GL_GOOGLE_include_directive : require

#include "srgb.glsl"

layout(location = 0) in vec2  in_texture_coordinate;
layout(location = 1) in float in_opacity;

// The sprites, in sRGB, which the texture turns into linear color when it is read.
layout(binding = SPRITE_ATLAS_UNIT) uniform sampler2D atlas;

layout(location = 0) out vec4 out_color;

void main()
{
    vec4 color = texture(atlas, in_texture_coordinate);

    // Back in sRGB, as drawn, for blending in sRGB.
    out_color = vec4(linear_to_srgb(color.rgb), color.a * in_opacity);
}
