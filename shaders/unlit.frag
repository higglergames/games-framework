#version 460 core
#extension GL_GOOGLE_include_directive : require

// Only the diffuse color is used, as the color of everything drawn.
#include "material.glsl"

layout(location = 0) out vec4 out_color;

void main()
{
    // In linear color like the lit shader.
    out_color = vec4(material.diffuse, 1.0);
}
