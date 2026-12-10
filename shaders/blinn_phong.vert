#version 460 core

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;

layout(std140, binding = CAMERA_BLOCK) uniform Camera
{
    mat4 view;
    mat4 projection;
    vec3 position;
} camera;

layout(std140, binding = MODEL_BLOCK) uniform Model
{
    mat4 model;
    mat4 normal_matrix;
};

layout(location = 0) out vec3 out_position;
layout(location = 1) out vec3 out_normal;

void main()
{
    vec4 world = model * vec4(in_position, 1.0);

    // The renderer works out the normal matrix once per object, so normals stay at right angles to the surface
    // when the model is scaled unevenly.
    out_normal   = mat3(normal_matrix) * in_normal;
    out_position = world.xyz;
    gl_Position  = camera.projection * camera.view * world;
}
