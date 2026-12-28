#version 460 core

layout(std140, binding = SPLASH_BLOCK) uniform Splash
{
    // Left, top, right and bottom, from -1 to 1 with y going up.
    vec4 rectangle;
    vec4 color;
    int  textured;
} splash;

layout(location = 0) out vec2 out_texture_coordinate;

// The quad's two triangles, from (0, 0) at its top left corner to (1, 1) at its bottom right one, made here so no
// vertex buffer is needed.
const vec2 CORNERS[6] = vec2[](vec2(0.0, 0.0), vec2(1.0, 0.0), vec2(1.0, 1.0), vec2(1.0, 1.0), vec2(0.0, 1.0), vec2(0.0, 0.0));

void main()
{
    const vec2 corner = CORNERS[gl_VertexID];

    // The image's rows go from the top, as the corners do.
    out_texture_coordinate = corner;
    gl_Position            = vec4(mix(splash.rectangle.x, splash.rectangle.z, corner.x), mix(splash.rectangle.y, splash.rectangle.w, corner.y), 0.0, 1.0);
}
