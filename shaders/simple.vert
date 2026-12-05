#version 460 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 color;

layout(std140, binding = 0) uniform Camera
{
    mat4 view;
    mat4 projection;
};

layout(std140, binding = 1) uniform Model
{
    mat4 model;
};

out vec3 vertex_color;

void main()
{
    gl_Position  = projection * view * model * vec4(position, 1.0);
    vertex_color = color;
}
