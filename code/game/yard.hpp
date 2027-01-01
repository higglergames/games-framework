#pragma once

#include "camera.hpp"
#include "directional_light.hpp"
#include "door.hpp"
#include "model.hpp"
#include "particle_system.hpp"
#include "renderer.hpp"
#include "scene.hpp"
#include "shadow_map.hpp"
#include "wanderer.hpp"

#include "graphics/opengl/shader_program.hpp"
#include "opengl/opengl_functions.hpp"
#include "opengl/pipeline_state.hpp"

// The world the demo shows: the house in its yard, whose front door opens, the wanderer walking around it, and snow falling over it all,
// lit by the sun and shadowed.
class Yard
{
public:
    // Loads the scene's shaders and the house from their folders. The OpenGL functions must outlive it. Throws if
    // a file can't be read, or the house lacks its walls, which the snow lands on, or its front door or the door's knob.
    Yard(const OpenGLFunctions& opengl, const std::filesystem::path& shaders_directory, const std::filesystem::path& models_directory);
    ~Yard();

    // The wanderer and the scene's objects refer to its models, so it stays where it is made.
    Yard(const Yard&)            = delete;
    Yard& operator=(const Yard&) = delete;

    [[nodiscard]] Scene&          scene();
    [[nodiscard]] const Wanderer& wanderer() const;
    [[nodiscard]] const Door&     door() const;

    // Uses an object that was clicked: the door's knob opens or closes the door. False if clicking the object does
    // nothing.
    [[nodiscard]] bool use(const SceneObject& object);

    // Moves the wanderer, the door and the snow on by elapsed. The wanderer runs from where the mouse ray meets the
    // ground. It stands still while held, such as while the gizmo drags it, and the door stops swinging.
    void update(std::chrono::duration<float> elapsed, const std::optional<math::ray>& mouse_ray, bool wanderer_held, bool door_held);

    // Draws the scene's shadows, then the scene into the window, of width by height pixels, cleared to the sky.
    void draw(Renderer& renderer, const Camera& camera, int width, int height);

private:
    void destroy_programs();

    // The house's objects, each placed where the model file put it, which stands the house on the origin with its
    // door facing +z, and the wanderer.
    [[nodiscard]] static Scene place(const Model& house, const Model& wanderer);

    // The scene's object with the name. Throws if there is none.
    [[nodiscard]] static SceneObject& object_named(Scene& scene, std::string_view name);

    // Snow over the whole scene, drifting a little, which melts away soon after it lands. Flakes over the house
    // land on top of its walls, under the roof, so none fall into the room behind the windows.
    [[nodiscard]] static ParticleSystem::settings snow_settings(const Model& house, const math::aabb& scene_bounds);

    const OpenGLFunctions& m_opengl;

    graphics::opengl::ShaderProgram m_lit_program;
    graphics::opengl::ShaderProgram m_shadow_program;

    // Lit as m_lit_program, for the snow, whose flakes are drawn instanced.
    graphics::opengl::ShaderProgram m_instanced_program;

    Model m_house;
    Model m_wanderer_model;
    Scene m_scene;

    // A small character run by a behaviour tree, which patrols the yard and runs from the mouse.
    Wanderer m_wanderer;

    Door m_door;

    // A small, flattened, low sphere, white and barely shiny.
    Model          m_snowflake;
    ParticleSystem m_snow;

    // Sunlight from above, in front and slightly to the right.
    directional_light m_sun;

    // Fitted around the scene every frame, since the gizmo can move objects.
    ShadowMap m_shadow_map;

    PipelineState m_solid_pipeline;

    // See-through surfaces are drawn over the solid ones, blended, and hidden by them, but without hiding anything
    // themselves.
    PipelineState m_see_through_pipeline;
};
