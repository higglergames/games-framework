#version 460 core

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;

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

layout(location = 0) out vec3 out_position;
layout(location = 1) out vec3 out_normal;

void main()
{
    vec4 world = model * vec4(in_position, 1.0);

    // The inverse transpose keeps normals at right angles to the surface when the model is scaled unevenly.
    out_normal   = transpose(inverse(mat3(model))) * in_normal;
    out_position = world.xyz;
    gl_Position  = camera.projection * camera.view * world;
}
