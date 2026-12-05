#version 460 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;

layout(std140, binding = 0) uniform Camera
{
    mat4 view;
    mat4 projection;
    vec3 position;
} camera;

layout(std140, binding = 1) uniform Model
{
    mat4 model;
};

out vec3 world_position;
out vec3 world_normal;

void main()
{
    vec4 world = model * vec4(position, 1.0);

    // The inverse transpose keeps normals at right angles to the surface when the model is scaled unevenly.
    world_normal   = transpose(inverse(mat3(model))) * normal;
    world_position = world.xyz;
    gl_Position    = camera.projection * camera.view * world;
}
