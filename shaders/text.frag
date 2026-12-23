#version 460 core
#extension GL_GOOGLE_include_directive : require

#include "srgb.glsl"

layout(location = 0) in vec2  in_texture_coordinate;
layout(location = 1) in vec3  in_color;
layout(location = 2) in float in_opacity;

// How much of each pixel the glyph covers, in the red channel.
layout(binding = FONT_ATLAS_UNIT) uniform sampler2D atlas;

layout(location = 0) out vec4 out_color;

void main()
{
    // Given in linear color like the lit shader's, and written in sRGB for blending in sRGB. The coverage is the
    // alpha, so blending smooths the edges.
    out_color = vec4(linear_to_srgb(in_color), texture(atlas, in_texture_coordinate).r * in_opacity);
}
