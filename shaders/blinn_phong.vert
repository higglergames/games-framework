#version 460 core
#extension GL_GOOGLE_include_directive : require

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;

#include "camera.glsl"

#include "model.glsl"

layout(location = 0) out vec3 out_position;
layout(location = 1) out vec3 out_normal;

// How much the surface shows, times the material's opacity: always all of it here. blinn_phong_instanced.vert
// gives each instance its own, such as a snowflake fading out.
layout(location = 2) out float out_opacity;

void main()
{
    vec4 world = model * vec4(in_position, 1.0);

    // The renderer works out the normal matrix once per object, so normals stay at right angles to the surface
    // when the model is scaled unevenly.
    out_normal   = mat3(normal_matrix) * in_normal;
    out_position = world.xyz;
    out_opacity  = 1.0;
    gl_Position  = camera.projection * camera.view * world;
}
