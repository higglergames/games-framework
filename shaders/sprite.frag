#version 460 core

layout(location = 0) in vec2 in_texture_coordinate;

// The sprites, in sRGB, which the texture turns into linear color when it is read.
layout(binding = SPRITE_ATLAS_UNIT) uniform sampler2D atlas;

layout(location = 0) out vec4 out_color;

void main()
{
    out_color = texture(atlas, in_texture_coordinate);
}
