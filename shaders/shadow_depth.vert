#version 460 core
#extension GL_GOOGLE_include_directive : require

layout(location = 0) in vec3 in_position;

#include "model.glsl"

// Only the light's view is used here.
#include "light.glsl"

void main()
{
    gl_Position = light.view_projection * model * vec4(in_position, 1.0);
}
