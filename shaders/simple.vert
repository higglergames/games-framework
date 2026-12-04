#version 460 core

// A triangle built from the vertex index, so no vertex buffer is needed.
const vec2 positions[3] = vec2[](
    vec2(-0.5, -0.5),
    vec2( 0.5, -0.5),
    vec2( 0.0,  0.5)
);

void main()
{
    gl_Position = vec4(positions[gl_VertexID], 0.0, 1.0);
}
