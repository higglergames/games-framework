#pragma once

#include "camera.hpp"
#include "directional_light.hpp"
#include "material.hpp"
#include "mathematics/mat4.hpp"
#include "mathematics/rgb.hpp"
#include "mathematics/vec3.hpp"
#include "mesh.hpp"
#include "model.hpp"
#include "opengl_functions.hpp"
#include "uniform_buffer.hpp"

// Draws meshes lit by a directional light. The data reaches the shaders through uniform buffers, at the
// bindings the shaders declare: Camera at 0, Model at 1, Light at 2 and Material at 3.
class Renderer
{
public:
    explicit Renderer(const OpenGLFunctions& opengl);

    // It owns its uniform buffers, which can't be copied.
    Renderer(const Renderer&)            = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Uploads the camera's matrices and position, used by every draw until the camera is set again.
    void set_camera(const Camera& camera) const;

    // Uploads the light, used by every draw until the light is set again.
    void set_light(const directional_light& light) const;

    // Draws the mesh with the bound shader program and the given material, placed in the world by model.
    void draw(const Mesh& mesh, const material& material, const math::mat4& model) const;

    // Draws each part of the model with its own material, all placed in the world by transform.
    void draw(const Model& model, const math::mat4& transform) const;

    // Draws the mesh's indices as lines of one color, for shaders such as outline that take the color from the
    // Material block's diffuse.
    void draw_lines(const Mesh& mesh, const math::rgb& color, const math::mat4& model) const;

private:
    // These match the std140 uniform blocks in the shaders. In std140 a vec3 takes 16 bytes unless a float
    // follows it, so each vec3 is followed by a float, used or not.
    struct camera_block
    {
        math::mat4 view;
        math::mat4 projection;
        math::vec3 position;
        float      unused { };
    };

    struct model_block
    {
        math::mat4 model;
    };

    struct light_block
    {
        math::vec3 direction;
        float      intensity { };
        math::rgb  color;
        float      ambient   { };
    };

    struct material_block
    {
        math::rgb diffuse;
        float     shininess { };
        math::rgb specular;
        float     unused    { };
    };

    static_assert(sizeof(camera_block)   == 36 * sizeof(float));
    static_assert(sizeof(model_block)    == 16 * sizeof(float));
    static_assert(sizeof(light_block)    ==  8 * sizeof(float));
    static_assert(sizeof(material_block) ==  8 * sizeof(float));

    UniformBuffer<camera_block>   m_camera_buffer;
    UniformBuffer<model_block>    m_model_buffer;
    UniformBuffer<light_block>    m_light_buffer;
    UniformBuffer<material_block> m_material_buffer;
};
