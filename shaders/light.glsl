// The sun's light and its shadow map's view, as Renderer's light_block writes it.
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

    // 1 to read the shadow map, or 0 when the light has none, so nothing blocks it.
    uint has_shadows;
} light;
