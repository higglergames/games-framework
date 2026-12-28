// Where the scene is seen from, as Renderer's camera_block writes it.
layout(std140, binding = CAMERA_BLOCK) uniform Camera
{
    mat4 view;
    mat4 projection;
    vec3 position;
} camera;
