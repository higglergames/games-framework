#version 460 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 color;

out vec3 vertex_color;

// A fixed view until there is a camera: tilt the cube so three faces show, and undo the 16:9 stretch.
const float ANGLE_Y      = radians(35.0);
const float ANGLE_X      = radians(25.0);
const float ASPECT_RATIO = 1280.0 / 720.0;

void main()
{
    const mat3 rotation_y = mat3(
        cos(ANGLE_Y), 0.0, -sin(ANGLE_Y),
        0.0,          1.0,  0.0,
        sin(ANGLE_Y), 0.0,  cos(ANGLE_Y));

    const mat3 rotation_x = mat3(
        1.0,  0.0,          0.0,
        0.0,  cos(ANGLE_X), sin(ANGLE_X),
        0.0, -sin(ANGLE_X), cos(ANGLE_X));

    const vec3 rotated = rotation_x * rotation_y * position;

    // OpenGL's depth runs into the screen, so flip z to keep the +z face nearest.
    gl_Position  = vec4(rotated.x / ASPECT_RATIO, rotated.y, -rotated.z, 1.0);
    vertex_color = color;
}
