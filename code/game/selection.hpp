#pragma once

#include "camera.hpp"
#include "gizmo.hpp"
#include "mesh.hpp"
#include "ray_hit.hpp"
#include "renderer.hpp"
#include "scene.hpp"

#include "graphics/opengl/shader_program.hpp"
#include "opengl/pipeline_state.hpp"

// Picking objects in the scene with the mouse: the object under the mouse is outlined in yellow, a left click
// selects it, outlined in white, and the gizmo then moves or turns the selected object. Objects that do something
// when they are clicked, such as a door's knob, do that instead of being selected.
class Selection
{
public:
    // Given the object that was clicked. True if the click did something, so the object isn't selected.
    using use_function = std::function<bool(const SceneObject&)>;

    // Loads the outlines' shaders.
    explicit Selection(const std::filesystem::path& shaders_directory);
    ~Selection();

    // It owns its shader program.
    Selection(const Selection&)            = delete;
    Selection& operator=(const Selection&) = delete;

    // The gizmo's handles keep their size in pixels of a viewport this tall.
    void set_viewport_height(int height);

    // Whether the gizmo is dragging a handle of the selected object. Keep updating the selection until it ends,
    // even with the mouse over the interface, so it sees the button released wherever that happens.
    [[nodiscard]] bool dragging() const;

    // Whether the gizmo is dragging this object.
    [[nodiscard]] bool holds(const SceneObject& object) const;

    // The gizmo follows the mouse ray and keys first, so grabbing a handle doesn't also select what is behind it.
    // Then the object under the mouse is found, and a left click selects it, when clicks is true. The interface
    // having the mouse or the keyboard leaves the gizmo alone, unless it is dragging. The mouse ray is nothing
    // when the mouse is elsewhere, such as over the interface. use is asked about a clicked object before it is
    // selected, and what was selected stays so when it says yes.
    void update(const platform::WindowInput& input, const std::optional<math::ray>& mouse_ray, const Camera& camera, Scene& scene, bool interface_has_mouse, bool interface_has_keyboard, bool clicks, const use_function& use);

    // The gizmo's mode, and the selected and hovered objects' names, one to a line, for the status text.
    [[nodiscard]] std::string status() const;

    // What the gizmo has done to the selected object so far, while it drags a handle.
    [[nodiscard]] std::optional<Gizmo::drag_amount> dragged(const Camera& camera) const;

    // Outlines the selected and hovered objects, through whatever is in front of them, and draws the gizmo over
    // everything.
    void draw(Renderer& renderer, const Camera& camera) const;

private:
    // Draws the object's box as lines, turned and moved with the object.
    void draw_box(Renderer& renderer, const SceneObject& object, const core::rgb& color) const;

    graphics::opengl::ShaderProgram m_unlit_program;

    // Outlines show through whatever is in front of them.
    PipelineState m_outline_pipeline;

    // The gizmo is drawn over a cleared depth buffer, so it shows in front of the scene while its own handles
    // still hide each other. Its rings are seen from inside too, so no faces are culled.
    PipelineState m_gizmo_pipeline;

    // From (0, 0, 0) to (1, 1, 1), scaled and moved onto an object's box.
    Mesh m_box_edges;

    Gizmo                  m_gizmo;
    SceneObject*           m_selected { };
    std::optional<ray_hit> m_hovered;
};
