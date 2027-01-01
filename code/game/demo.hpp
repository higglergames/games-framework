#pragma once

#include "application.hpp"
#include "audio.hpp"
#include "camera.hpp"
#include "game.hpp"
#include "interface_font.hpp"
#include "options_menu.hpp"
#include "orbit_camera_controller.hpp"
#include "renderer.hpp"
#include "selection.hpp"
#include "showcase.hpp"
#include "sprite_atlas.hpp"
#include "sprite_renderer.hpp"
#include "star_demo.hpp"
#include "status_text.hpp"
#include "text_renderer.hpp"
#include "yard.hpp"
#include "graphics/opengl/shader_program.hpp"
#include "opengl/pipeline_state.hpp"

// What the framework's demo shows once it has loaded: the yard, which the mouse picks objects in and the gizmo
// moves them, the camera, which the middle mouse button orbits, the star's demo of the interface, the status text,
// and the options menu, which Escape opens over it all.
//
// In the showcase, the camera flies along its timeline instead, with only the yard on the screen and nothing taking
// the input.
class Demo final : public Game
{
public:
    // Loads everything from the folders beside the app, keeping the font and sprite atlases in the user folder's cache
    // folder, and starts the music, round and round, if there is any. The application must outlive it. Throws if a file
    // it needs can't be read.
    Demo(Application& application, bool showcase);
    ~Demo() override;

    // It owns its shader programs.
    Demo(const Demo&)            = delete;
    Demo& operator=(const Demo&) = delete;

    // The camera, the gizmo, the renderers, the interface's layout, and the font, made again for a new scale.
    void resize(int width, int height, float interface_scale) override;

    void update(platform::WindowInput& input, std::chrono::duration<float> elapsed) override;

    // The yard, then the interface over it.
    void draw() override;

private:
    void destroy_programs();

    // Escape opens the options menu, or closes it when it is open, unless it takes the keyboard away from a text field.
    // The showcase has no menu, so there it quits.
    void use_escape(const platform::WindowInput& input);

    // Moves the options menu on, and does what was clicked in it.
    void update_menu(const platform::WindowInput& input, std::chrono::duration<float> elapsed);

    [[nodiscard]] Button::style   button_style() const;
    [[nodiscard]] Checkbox::style checkbox_style() const;

    // Loads a sound from the sounds folder, or says why it can't and gives nothing.
    [[nodiscard]] static std::optional<Sound> load_sound(const std::filesystem::path& path);
    [[nodiscard]] static std::optional<Music> load_music(const std::filesystem::path& path);

    // From the camera through the mouse, when the mouse is over the window and the scene has it.
    [[nodiscard]] std::optional<math::ray> mouse_ray(const platform::WindowInput& input, bool interface_has_mouse) const;

    // Adds the status and the gizmo's label to the text renderer.
    void add_status_text();

    Application& m_application;

    Yard      m_yard;
    Selection m_selection;

    graphics::opengl::ShaderProgram m_text_program;
    graphics::opengl::ShaderProgram m_sprite_program;
    PipelineState m_overlay_pipeline;

    InterfaceFont m_font;

    // The images in the sprites folder, packed into one texture, kept in the cache folder so later starts don't
    // pack them again.
    SpriteAtlas m_sprite_atlas;

    // A click for the buttons, a toggle for the checkboxes and music behind it all. The app still runs without
    // them, or without an audio output.
    std::optional<Sound> m_click_sound;
    std::optional<Sound> m_toggle_sound;
    std::optional<Music> m_music;

    StarDemo    m_star_demo;
    OptionsMenu m_options_menu;
    Showcase    m_showcase;
    StatusText  m_status_text;

    Renderer       m_renderer;
    TextRenderer   m_text_renderer;
    SpriteRenderer m_sprite_renderer;

    Camera m_camera;

    // Middle mouse drag orbits, Shift + middle mouse drag pans and the wheel zooms.
    OrbitCameraController m_camera_controller;

    // The window's size in pixels and in interface pixels, at the last resize.
    int        m_width  { 1 };
    int        m_height { 1 };
    core::vec2 m_interface_size { };

    // Whether the menu was open at the last update, to tell when it closes.
    bool m_menu_was_open { };
};
