#version 460 core

in vec3 world_position;
in vec3 world_normal;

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

out vec4 color;

void main()
{
    // Interpolating between vertices shortens the normal, so it is normalized again.
    vec3 normal    = normalize(world_normal);
    vec3 to_light  = normalize(-light.direction);
    vec3 to_camera = normalize(camera.position - world_position);

    // Blinn-Phong: the highlight is brightest where the normal lines up with the half vector, the direction
    // halfway between the light and the camera.
    vec3 half_vector = normalize(to_light + to_camera);

    float diffuse_amount  = max(dot(normal, to_light), 0.0);
    float specular_amount = 0.0;

    // Surfaces facing away from the light get no highlight.
    if (diffuse_amount > 0.0)
    {
        specular_amount = pow(max(dot(normal, half_vector), 0.0), material.shininess);
    }

    vec3 light_color = light.color * light.intensity;

    vec3 ambient  = light.ambient * light_color * material.diffuse;
    vec3 diffuse  = diffuse_amount * light_color * material.diffuse;
    vec3 specular = specular_amount * light_color * material.specular;

    color = vec4(ambient + diffuse + specular, 1.0);
}
