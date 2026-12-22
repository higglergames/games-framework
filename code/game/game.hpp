#pragma once

#include "audio.hpp"
#include "demo.hpp"
#include "splash_screen.hpp"
#include "files/settings_file.hpp"
#include "opengl/opengl_debug_output.hpp"
#include "opengl/opengl_functions.hpp"
#include "opengl/pipeline_state.hpp"
#include "opengl/shader_program.hpp"
#include "platforms/window_manager.hpp"

// The framework's demo as a whole: its window, the player's settings, the splash screen, which shows while the
// demo loads behind it, and the loop that runs the demo a frame at a time until the window closes.
//
// The loop switches the window between fullscreen and a window with F11, Alt+Enter and the menu's checkbox, opens
// and closes the menu with Escape, sets the demo up for the window's size and display scale when they change, and
// saves the settings when the menu closes. While another app's window is active, it draws about 20 frames a second
// and is silent. While its window is minimized, it is silent and draws nothing.
class Game
{
public:
    // Opens the window, hidden, and loads the splash screen. The data is in folders in app_directory, and the
    // settings and caches are written to user_directory. showcase
    // flies the camera along cinematics/showcase.txt, with only the scene on the screen, as a demo reel. Throws if
    // the window or a file the splash screen needs can't be made.
    Game(const std::filesystem::path& app_directory, const std::filesystem::path& user_directory, bool showcase);

    // It owns the window and everything drawn into it.
    Game(const Game&)            = delete;
    Game& operator=(const Game&) = delete;

    // Shows the window and the splash screen, loads the demo behind it, and runs it until the window closes.
    void run();

private:
    // The OpenGL functions, once the window's context is current, with the graphics module's loaded too.
    [[nodiscard]] static OpenGLFunctions load_opengl();

    // Fades the logo in while nothing else can be drawn. False if the window was closed meanwhile.
    [[nodiscard]] bool fade_in_splash();

    // One frame of the logo fading in.
    void fade_in_frame();

    // Runs the demo a frame at a time until the window closes. Frames go on while the window is dragged or
    // resized.
    void loop(Demo& demo, Audio& audio);

    // One frame of the demo, with the input since the frame before.
    void frame(Demo& demo, Audio& audio);

    // How long since the last frame, a frame starting at now. The clock is read once a frame, and everything that
    // moves is moved on by the time since the last frame, from the splash screen on.
    [[nodiscard]] std::chrono::duration<float> next_frame_time(std::chrono::steady_clock::time_point now);

    // Into the window at its size now, since while the splash is alone on the screen nothing else sets the
    // viewport, which would stay at the size the window had when the context was made, such as before a fullscreen
    // start.
    void draw_splash();

    // Switches the window, keeps the menu's checkbox showing whether it is fullscreen, and saves that straight
    // away. The window stays as it is if it can't switch.
    void set_fullscreen(Demo& demo, const Audio& audio, bool fullscreen);

    // The volumes and fullscreen, kept in the user's folder between runs. Not in the showcase, which only reads
    // them.
    void save_settings(const Audio& audio);

    // A volume from the settings, from 0 to 1.
    [[nodiscard]] float saved_volume(std::string_view name) const;

    std::filesystem::path m_app_directory;
    std::filesystem::path m_user_directory;
    bool                  m_showcase { };

    SettingsFile m_settings;

    platform::WindowManager m_window_manager;

    OpenGLFunctions m_opengl;

    // In Debug builds, OpenGL mistakes are printed as they happen, and break into an attached debugger.
    OpenGLDebugOutput m_debug_output;

    // The splash screen goes up first, with only its own shaders and logo, so there is something to see while
    // everything else loads.
    ShaderProgram m_splash_program;
    PipelineState m_overlay_pipeline;
    SplashScreen  m_splash;

    // The time loading takes lands in the first frame after it, which the splash screen counts towards its minimum
    // time while it still hides the scene.
    std::chrono::steady_clock::time_point m_last_frame { std::chrono::steady_clock::now() };

    // The window size and display scale the demo was last set up for. None yet, so the first frame sets them up.
    int   m_applied_width  { };
    int   m_applied_height { };
    float m_applied_scale  { };

    // The fullscreen the menu's checkbox asked for, which the window switches to at the start of the next frame.
    std::optional<bool> m_requested_fullscreen;
};
