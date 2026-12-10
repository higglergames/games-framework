#version 460 core

layout(location = 0) in vec3 in_position;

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

void main()
{
    gl_Position = camera.projection * camera.view * model * vec4(in_position, 1.0);
}
