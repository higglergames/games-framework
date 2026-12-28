// Where the mesh being drawn is, as Renderer's model_block writes it.
layout(std140, binding = MODEL_BLOCK) uniform Model
{
    mat4 model;
    mat4 normal_matrix;
};
