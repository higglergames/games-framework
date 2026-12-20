#version 460 core
#extension GL_GOOGLE_include_directive : require

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;

#include "camera.glsl"

// Each instance's placement and opacity, one after another from the draw's base instance, as
// Renderer::draw_instanced writes them. In std430 opacity takes 16 bytes, three of them unused.
struct instance
{
    mat4  model;
    mat4  normal_matrix;
    float opacity;
};

layout(std430, binding = INSTANCE_STORAGE) readonly buffer Instances
{
    instance instances[];
};

layout(location = 0) out vec3 out_position;
layout(location = 1) out vec3 out_normal;

// How much the instance shows, times the material's opacity, such as a snowflake fading out.
layout(location = 2) out float out_opacity;

void main()
{
    instance placed = instances[gl_BaseInstance + gl_InstanceID];

    mat4 model         = placed.model;
    mat4 normal_matrix = placed.normal_matrix;

    vec4 world = model * vec4(in_position, 1.0);

    // The renderer works out the normal matrix once per instance, so normals stay at right angles to the surface
    // when the model is scaled unevenly.
    out_normal   = mat3(normal_matrix) * in_normal;
    out_position = world.xyz;
    out_opacity  = placed.opacity;
    gl_Position  = camera.projection * camera.view * world;
}
