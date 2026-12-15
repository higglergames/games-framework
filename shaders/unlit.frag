#version 460 core

// Only the diffuse color is used, as the color of everything drawn.
layout(std140, binding = MATERIAL_BLOCK) uniform Material
{
    vec3  diffuse;
    float shininess;
    vec3  specular;
    float opacity;
} material;

layout(location = 0) out vec4 out_color;

void main()
{
    // In linear color like the lit shader.
    out_color = vec4(material.diffuse, 1.0);
}
