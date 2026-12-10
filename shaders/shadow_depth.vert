#version 460 core

layout(location = 0) in vec3 in_position;

layout(std140, binding = MODEL_BLOCK) uniform Model
{
    mat4 model;
    mat4 normal_matrix;
};

// Only the light's view is used here.
layout(std140, binding = LIGHT_BLOCK) uniform Light
{
    mat4  view_projection;
    vec3  direction;
    float intensity;
    vec3  color;
    float ambient;
    float shadow_normal_offset;
    float shadow_bias;
} light;

void main()
{
    gl_Position = light.view_projection * model * vec4(in_position, 1.0);
}
