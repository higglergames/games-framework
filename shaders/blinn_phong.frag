#version 460 core

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;

layout(std140, binding = CAMERA_BLOCK) uniform Camera
{
    mat4 view;
    mat4 projection;
    vec3 position;
} camera;

layout(std140, binding = LIGHT_BLOCK) uniform Light
{
    // Moves world positions to the shadow map's view, from -1 to 1 inside it.
    mat4  view_projection;
    vec3  direction;
    float intensity;
    vec3  color;
    float ambient;

    // How far to move a point along its normal before looking it up, and how much nearer to the light to make
    // it, so surfaces don't shadow themselves.
    float shadow_normal_offset;
    float shadow_bias;
} light;

// The scene's depth seen from the light. Each read compares a depth with it: 1 if nothing is nearer to the
// light there, 0 if something is.
layout(binding = SHADOW_MAP_UNIT) uniform sampler2DShadow shadow_map;

layout(std140, binding = MATERIAL_BLOCK) uniform Material
{
    vec3  diffuse;
    float shininess;
    vec3  specular;
    float opacity;
} material;

layout(location = 0) out vec4 out_color;

const float PI = 3.14159265;

// How much of the light reaches the point, from 0 in full shadow to 1 fully lit.
float light_reaching(vec3 normal)
{
    vec3 position = in_position + normal * light.shadow_normal_offset;

    // An orthographic view has no perspective divide, so this is already from -1 to 1. Texture coordinates and
    // depths go from 0 to 1.
    vec3 shadow_position = (light.view_projection * vec4(position, 1.0)).xyz * 0.5 + 0.5;

    // Outside the shadow map nothing is known to block the light.
    if (any(lessThan(shadow_position, vec3(0.0))) || any(greaterThan(shadow_position, vec3(1.0))))
    {
        return 1.0;
    }

    float reference = shadow_position.z - light.shadow_bias;
    vec2  texel     = 1.0 / vec2(textureSize(shadow_map, 0));

    // Percentage-closer filtering: the average of 3 x 3 comparisons around the point, each already a blend of
    // 4 texels, softens the shadow's edge.
    float lit = 0.0;

    for (int y = -1; y <= 1; ++y)
    {
        for (int x = -1; x <= 1; ++x)
        {
            lit += texture(shadow_map, vec3(shadow_position.xy + vec2(x, y) * texel, reference));
        }
    }

    return lit / 9.0;
}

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

    // Shadows only take away the direct light. The ambient light comes from everywhere, so it stays.
    float in_light = diffuse_amount > 0.0 ? light_reaching(normal) : 0.0;

    vec3 ambient  = light.ambient * light_color * material.diffuse;
    vec3 diffuse  = in_light * diffuse_amount * light_color * material.diffuse;
    vec3 specular = in_light * specular_amount * light_color * material.specular;

    // In linear color. The framebuffer turns it into sRGB for the screen. The alpha only matters where the
    // pipeline blends, for see-through surfaces.
    out_color = vec4(ambient + diffuse + specular, material.opacity);
}
