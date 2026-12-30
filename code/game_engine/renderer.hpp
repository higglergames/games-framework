#pragma once

#include "camera.hpp"
#include "directional_light.hpp"
#include "material.hpp"
#include "mesh.hpp"
#include "model.hpp"
#include "model_look.hpp"
#include "scene.hpp"
#include "shadow_map.hpp"
#include "core/rgb.hpp"
#include "core/vec3.hpp"
#include "graphics/opengl/commands.hpp"
#include "graphics/opengl/sampler.hpp"
#include "graphics/opengl/texture.hpp"
#include "mathematics/mat4.hpp"
#include "opengl/storage_ring.hpp"
#include "opengl/uniform_buffer.hpp"
#include "opengl/uniform_ring.hpp"

// Which parts of a model a draw covers: the solid ones, drawn first and into the shadow map, or the see-through ones,
// drawn after them with a pipeline that blends and doesn't write depth.
enum class draw_pass
{
    solid,
    see_through
};

// Draws meshes lit by a directional light. The data reaches the shaders through uniform buffers, at the
// Camera, Model, Light and Material binding points in ShaderBindings. Each draw's Model and Material blocks get a
// place of their own in one buffer, so the many small draws, such as snowflakes, don't wait on each other.
class Renderer
{
public:
    // One placing of a mesh drawn many times in one call, as blinn_phong_instanced.vert reads it in std430.
    struct instance
    {
        math::mat4 model;
        math::mat4 normal_matrix;

        // Multiplies the material's opacity, such as for a piece fading out.
        float opacity   { };
        float unused[3] { };
    };

     Renderer();
    ~Renderer();

    // It owns its uniform buffers, which can't be copied.
    Renderer(const Renderer&)            = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Call once at the start of each frame, before drawing, so the frame's draws go to a part of the per-draw
    // buffer the GPU is done with.
    void begin_frame();

    // Uploads the camera's matrices and position, used by every draw until the camera is set again.
    void set_camera(const Camera& camera);

    // Uploads the light and the shadow map's view of it, and binds the shadow map, used by every draw until the light is
    // set again. The shadow map must be drawn before the lit draws, and can be drawn after this.
    void set_light(const directional_light& light, const ShadowMap& shadow_map);

    // Uploads a light that nothing blocks, used by every draw until the light is set again. No shadow map
    // is needed.
    void set_light(const directional_light& light);

    // Draws the mesh with the bound shader program and the given material, placed in the world by model. A
    // see-through material only shows through when the pipeline blends, and is best drawn after everything solid.
    void draw(const Mesh& mesh, const material& material, const math::mat4& model);

    // Draws the parts of every object of the model that belong to the pass, with the look, placed in the world by
    // placement, which can also scale it. The look decides the pass too: below an opacity of 1 every part is
    // see-through. So call it in both passes with the same look, and each part is drawn once, or not at all at an
    // opacity of 0. See-through models go farthest first.
    void draw(draw_pass pass, const Model& model, const math::mat4& placement, const model_look& look);

    // Draws one object of a model, the same way.
    void draw(draw_pass pass, const Model::object& object, const math::mat4& placement, const model_look& look);

    // Draws the mesh once for each instance, in one call, with the given material, its opacity times each
    // instance's. The bound shader program reads the instances, as blinn_phong_instanced.vert does. Later
    // instances draw over earlier ones, so see-through ones go farthest first.
    void draw_instanced(const Mesh& mesh, const material& material, std::span<const instance> instances);

    // Draws the solid parts of every object. In the shadow map these are all that is drawn, so see-through parts
    // cast no shadow.
    void draw_solid(const Scene& scene);

    // Draws the see-through parts of every object, farthest object from the camera first, so nearer ones blend over
    // farther ones. Draw them after the solid parts, with a pipeline that blends and doesn't write depth, so they
    // don't hide each other.
    void draw_see_through(const Scene& scene, const Camera& camera);

    // Draws the mesh's indices as primitives of one color, for the unlit shader, which takes the color from the
    // Material block's diffuse.
    void draw_unlit(const Mesh& mesh, graphics::opengl::command_primitive primitive, const core::rgb& color, const math::mat4& model);

private:
    // These match the std140 uniform blocks in shaders/camera.glsl, model.glsl, light.glsl and material.glsl,
    // which the shaders include. In std140 a vec3 takes 16 bytes unless a float follows it, so each vec3 is
    // followed by a float, used or not.
    struct camera_block
    {
        math::mat4 view;
        math::mat4 projection;
        core::vec3 position { };
        float      unused   { };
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
        core::vec3 direction            { };
        float      intensity            { };
        core::rgb  color                { };
        float      ambient              { };
        float      shadow_normal_offset { };
        float      shadow_bias          { };

        // 1 to read the shadow map, or 0 for no shadows.
        std::uint32_t has_shadows { };
        float         unused      { };
    };

    struct material_block
    {
        core::rgb diffuse   { };
        float     shininess { };
        core::rgb specular  { };
        float     opacity   { };
    };

    static_assert(sizeof(camera_block)   == 36 * sizeof(float));
    static_assert(sizeof(model_block)    == 32 * sizeof(float));
    static_assert(sizeof(light_block)    == 28 * sizeof(float));
    static_assert(sizeof(material_block) ==  8 * sizeof(float));
    static_assert(sizeof(instance)       == 36 * sizeof(float));

    // Each field's std140 offset in bytes, so swapping two fields of the same size doesn't compile either.
    static_assert(offsetof(camera_block, view)       ==   0);
    static_assert(offsetof(camera_block, projection) ==  64);
    static_assert(offsetof(camera_block, position)   == 128);

    static_assert(offsetof(model_block, model)         ==  0);
    static_assert(offsetof(model_block, normal_matrix) == 64);

    static_assert(offsetof(light_block, view_projection)      ==   0);
    static_assert(offsetof(light_block, direction)            ==  64);
    static_assert(offsetof(light_block, intensity)            ==  76);
    static_assert(offsetof(light_block, color)                ==  80);
    static_assert(offsetof(light_block, ambient)              ==  92);
    static_assert(offsetof(light_block, shadow_normal_offset) ==  96);
    static_assert(offsetof(light_block, shadow_bias)          == 100);
    static_assert(offsetof(light_block, has_shadows)          == 104);

    static_assert(offsetof(material_block, diffuse)   ==  0);
    static_assert(offsetof(material_block, shininess) == 12);
    static_assert(offsetof(material_block, specular)  == 16);
    static_assert(offsetof(material_block, opacity)   == 28);

    static_assert(offsetof(instance, model)         ==   0);
    static_assert(offsetof(instance, normal_matrix) ==  64);
    static_assert(offsetof(instance, opacity)       == 128);

    // Draws the mesh with the given material and placement, which the parts of one object share.
    void draw(const Mesh& mesh, const material& material, const model_block& placement);

    // Draws the parts that belong to the pass with the look, all placed by placement.
    void draw_parts(draw_pass pass, const std::deque<Model::part>& parts, const math::mat4& placement, const model_look& look);

    // The light block for a light without shadows, as the shaders read it.
    [[nodiscard]] static light_block block_of(const directional_light& light);

    // The material block for a draw, as the shaders read it.
    [[nodiscard]] static material_block block_of(const material& material);

    UniformBuffer<camera_block> m_camera_buffer;
    UniformBuffer<light_block>  m_light_buffer;

    // Bound for a light without shadows. The lit shaders don't read it then, but OpenGL needs a depth texture and a
    // comparing sampler there all the same.
    graphics::opengl::Texture m_no_shadows;
    graphics::opengl::Sampler m_no_shadows_sampler;

    UniformRing<model_block, material_block> m_draw_blocks;
    StorageRing<instance>                    m_instances;
};
