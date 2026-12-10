#version 460 core

layout(location = 0) in vec2 in_position;
layout(location = 1) in vec2 in_texture_coordinate;

layout(std140, binding = SPRITE_BLOCK) uniform Sprite
{
    mat4 projection;
} sprite;

layout(location = 0) out vec2 out_texture_coordinate;

void main()
{
    out_texture_coordinate = in_texture_coordinate;
    gl_Position            = sprite.projection * vec4(in_position, 0.0, 1.0);
}
