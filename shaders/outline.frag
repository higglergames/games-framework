#version 460 core

// Only the diffuse color is used, as the color of the lines.
layout(std140, binding = 3) uniform Material
{
    vec3  diffuse;
    float shininess;
    vec3  specular;
} material;

layout(location = 0) out vec4 out_color;

void main()
{
    // Unlit, in linear color like the lit shader.
    out_color = vec4(material.diffuse, 1.0);
}
