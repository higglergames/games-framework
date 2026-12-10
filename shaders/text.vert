#version 460 core

layout(location = 0) in vec2 in_position;
layout(location = 1) in vec2 in_texture_coordinate;
layout(location = 2) in vec3 in_color;

layout(std140, binding = TEXT_BLOCK) uniform Text
{
    mat4 projection;
} text;

layout(location = 0) out vec2 out_texture_coordinate;
layout(location = 1) out vec3 out_color;

void main()
{
    out_texture_coordinate = in_texture_coordinate;
    out_color              = in_color;
    gl_Position            = text.projection * vec4(in_position, 0.0, 1.0);
}
