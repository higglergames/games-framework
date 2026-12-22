#pragma once

#include "audio.hpp"
#include "camera.hpp"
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
#include "opengl/pipeline_state.hpp"
#include "opengl/shader_program.hpp"

// What the framework's demo shows once it has loaded: the yard, which the mouse picks objects in and the gizmo
// moves them, the camera, which the middle mouse button orbits, the star's demo of the interface, the status text,
// and the options menu, which Escape opens over it all.
//
// In the showcase, the camera flies along its timeline instead, with only the yard on the screen and nothing taking
// the input.
class Demo
{
public:
    // What a frame asks of the game around the demo.
    struct requests
    {
        // Quit was clicked in the menu, or the showcase ended.
        bool close { };

        // The menu's fullscreen checkbox was clicked. It is clicked after the frame's size was set up, so the window
        // switches at the start of the next frame, and this one is drawn at the size it started with.
        std::optional<bool> fullscreen;

        // The menu closed, so its volumes can be saved.
        bool menu_closed { };
    };

    // Loads everything from the folders beside the app, keeping the font and sprite atlases in user_directory's
    // cache folder. The OpenGL functions and the audio must outlive it. The menu's fullscreen checkbox starts at
    // fullscreen. Throws if a file it needs can't be read.
    Demo(const OpenGLFunctions& opengl, Audio& audio, const std::filesystem::path& app_directory, const std::filesystem::path& user_directory, float display_scale, bool fullscreen, bool showcase);

    // Its parts refer to each other, so it stays where it is made.
    Demo(const Demo&)            = delete;
    Demo& operator=(const Demo&) = delete;

    // Starts the music, round and round, if there is any.
    void start_music();

    // Sets everything up for a window of width by height pixels at the display scale: the camera, the gizmo, the
    // renderers, the interface's layout, and the font, made again for a new scale.
    void resize(int width, int height, float display_scale);

    [[nodiscard]] bool showcase() const;

    // Whether a text field has the keyboard, which keeps Escape for itself.
    [[nodiscard]] bool has_keyboard() const;

    [[nodiscard]] bool menu_open() const;

    // Opens the options menu, or closes it when it is open.
    void toggle_menu();

    // Ticks the menu's fullscreen checkbox or not, such as when a shortcut switched the window.
    void set_fullscreen(bool fullscreen);

    // Counts the frame rate from now again, such as when the scene first shows.
    void restart_frame_count(std::chrono::steady_clock::time_point now);

    // Moves everything on by elapsed, a frame shown at now, following the input.
    [[nodiscard]] requests update(platform::WindowInput& input, std::chrono::steady_clock::time_point now, std::chrono::duration<float> elapsed);

    // Draws the yard, then the interface over it, into the window.
    void draw();

    // Sprites, text and the splash screen go over everything, with their partly covered edge pixels blended into
    // what is behind. Their shaders write sRGB themselves, so they blend in sRGB, as in an art tool: a 59% black
    // shade over white is the 105 it was drawn as, not the 172 blending in linear color gives.
    [[nodiscard]] static PipelineState::settings overlay_settings();

private:
    [[nodiscard]] Button::style   button_style() const;
    [[nodiscard]] Checkbox::style checkbox_style() const;

    // Loads a sound from the sounds folder, or says why it can't and gives nothing.
    [[nodiscard]] static std::optional<Sound> load_sound(const std::filesystem::path& path);
    [[nodiscard]] static std::optional<Music> load_music(const std::filesystem::path& path);

    // From the camera through the mouse, when the mouse is over the window and the scene has it.
    [[nodiscard]] std::optional<math::ray> mouse_ray(const platform::WindowInput& input, bool interface_has_mouse) const;

    // Adds the status and the gizmo's label to the text renderer.
    void add_status_text();

    const OpenGLFunctions& m_opengl;
    Audio&                 m_audio;

    Yard      m_yard;
    Selection m_selection;

    ShaderProgram m_text_program;
    ShaderProgram m_sprite_program;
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
