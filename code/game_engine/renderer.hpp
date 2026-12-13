#pragma once

#include "camera.hpp"
#include "commands.hpp"
#include "directional_light.hpp"
#include "material.hpp"
#include "mathematics/mat4.hpp"
#include "core/rgb.hpp"
#include "mathematics/vec3.hpp"
#include "mesh.hpp"
#include "opengl_functions.hpp"
#include "scene.hpp"
#include "scene_object.hpp"
#include "shadow_map.hpp"
#include "uniform_buffer.hpp"

// Draws meshes lit by a directional light. The data reaches the shaders through uniform buffers, at the
// Camera, Model, Light and Material binding points in ShaderBindings.
class Renderer
{
public:
    explicit Renderer(const OpenGLFunctions& opengl);

    // It owns its uniform buffers, which can't be copied.
    Renderer(const Renderer&)            = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Uploads the camera's matrices and position, used by every draw until the camera is set again.
    void set_camera(const Camera& camera) const;

    // Uploads the light and the shadow map's view of it, used by every draw until the light is set again.
    void set_light(const directional_light& light, const ShadowMap& shadow_map) const;

    // Draws the mesh with the bound shader program and the given material, placed in the world by model.
    void draw(const Mesh& mesh, const material& material, const math::mat4& model) const;

    // Draws each part of the object with its own material, placed where the object is in the world.
    void draw(const SceneObject& object) const;

    // Draws every object of the scene.
    void draw(const Scene& scene) const;

    // Draws the mesh's indices as primitives of one color, for the unlit shader, which takes the color from the
    // Material block's diffuse.
    void draw_unlit(const Mesh& mesh, Primitive primitive, const core::rgb& color, const math::mat4& model) const;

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

    // normal_matrix turns the normals. It is worked out once per object here, rather than for every vertex in
    // the shader. The unlit and shadow shaders don't use it.
    struct model_block
    {
        math::mat4 model;
        math::mat4 normal_matrix;
    };

    struct light_block
    {
        math::mat4 view_projection;
        math::vec3 direction;
        float      intensity            { };
        core::rgb  color;
        float      ambient              { };
        float      shadow_normal_offset { };
        float      shadow_bias          { };
        float      unused[2]            { };
    };

    struct material_block
    {
        core::rgb diffuse;
        float     shininess { };
        core::rgb specular;
        float     unused    { };
    };

    static_assert(sizeof(camera_block)   == 36 * sizeof(float));
    static_assert(sizeof(model_block)    == 32 * sizeof(float));
    static_assert(sizeof(light_block)    == 28 * sizeof(float));
    static_assert(sizeof(material_block) ==  8 * sizeof(float));

    // Draws the mesh with the given material and placement, which the parts of one object share.
    void draw(const Mesh& mesh, const material& material, const model_block& placement) const;

    UniformBuffer<camera_block>   m_camera_buffer;
    UniformBuffer<model_block>    m_model_buffer;
    UniformBuffer<light_block>    m_light_buffer;
    UniformBuffer<material_block> m_material_buffer;

    Commands m_commands;
};
