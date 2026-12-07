#version 460 core

layout(location = 0) in vec2 in_texture_coordinate;

layout(std140, binding = 4) uniform Text
{
    mat4 projection;
    vec3 color;
} text;

// How much of each pixel the glyph covers, in the red channel.
layout(binding = 1) uniform sampler2D atlas;

layout(location = 0) out vec4 out_color;

void main()
{
    // In linear color like the lit shader. The coverage is the alpha, so blending smooths the edges.
    out_color = vec4(text.color, texture(atlas, in_texture_coordinate).r);
}
