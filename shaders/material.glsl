// How the surface being drawn looks, as Renderer's material_block writes it.
layout(std140, binding = MATERIAL_BLOCK) uniform Material
{
    vec3  diffuse;
    float shininess;
    vec3  specular;
    float opacity;
} material;
