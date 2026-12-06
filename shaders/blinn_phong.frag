#version 460 core

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;

layout(std140, binding = 0) uniform Camera
{
    mat4 view;
    mat4 projection;
    vec3 position;
} camera;

layout(std140, binding = 2) uniform Light
{
    vec3  direction;
    float intensity;
    vec3  color;
    float ambient;
} light;

layout(std140, binding = 3) uniform Material
{
    vec3  diffuse;
    float shininess;
    vec3  specular;
} material;

layout(location = 0) out vec4 out_color;

const float PI = 3.14159265;

void main()
{
    // Interpolating between vertices shortens the normal, so it is normalized again.
    vec3 normal    = normalize(in_normal);
    vec3 to_light  = normalize(-light.direction);
    vec3 to_camera = normalize(camera.position - in_position);

    // Blinn-Phong: the highlight is brightest where the normal lines up with the half vector, the direction
    // halfway between the light and the camera.
    vec3 half_vector = normalize(to_light + to_camera);

    float diffuse_amount  = max(dot(normal, to_light), 0.0);
    float specular_amount = 0.0;

    // Surfaces facing away from the light get no highlight. The (shininess + 8) / (8 pi) factor keeps the total
    // reflected light about the same at any shininess: a wide highlight is dim and a small one is bright. Like
    // the diffuse light, it is scaled by how directly the light hits the surface.
    if (diffuse_amount > 0.0)
    {
        float normalization = (material.shininess + 8.0) / (8.0 * PI);

        specular_amount = normalization * pow(max(dot(normal, half_vector), 0.0), material.shininess) * diffuse_amount;
    }

    vec3 light_color = light.color * light.intensity;

    vec3 ambient  = light.ambient * light_color * material.diffuse;
    vec3 diffuse  = diffuse_amount * light_color * material.diffuse;
    vec3 specular = specular_amount * light_color * material.specular;

    // In linear color. The framebuffer turns it into sRGB for the screen.
    out_color = vec4(ambient + diffuse + specular, 1.0);
}
