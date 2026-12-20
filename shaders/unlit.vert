#version 460 core
#extension GL_GOOGLE_include_directive : require

layout(location = 0) in vec3 in_position;

#include "camera.glsl"

#include "model.glsl"

void main()
{
    gl_Position = camera.projection * camera.view * model * vec4(in_position, 1.0);
}
