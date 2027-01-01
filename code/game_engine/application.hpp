#pragma once

#include "audio.hpp"
#include "debug_keys.hpp"
#include "game.hpp"
#include "splash_screen.hpp"
#include "files/settings_file.hpp"
#include "graphics/opengl/shader_program.hpp"
#include "opengl/opengl_debug_output.hpp"
#include "opengl/opengl_functions.hpp"
#include "opengl/pipeline_state.hpp"
#include "platforms/app_folders.hpp"
#include "platforms/window_manager.hpp"

// The app around a game: its window, the player's settings, the sound, the splash screen, which shows while the game
// loads behind it, and the loop that runs the game a frame at a time until the window closes. A game's main() is only:
//
//     int main()
//     {
//         return Application::run({ .name = "Tic-Tac-Toe" }, [](Application& application)
//         {
//             return std::make_unique<TicTacToe>(application);
//         });
//     }
//
// F11 and Alt+Enter switch the window between fullscreen and a window. While another app's window is active, it draws
// about 30 frames a second and is silent. While its window is minimized, it is silent and draws nothing. In Debug builds
// it has the DebugKeys.
//
// Beside the executable it needs splash/logo.png, and splash.vert, splash.frag and srgb.glsl in shaders. It writes to a
// folder with the game's name in the user's %LOCALAPPDATA%: settings.txt, and log.txt in a build without a console.
class Application
{
public:
    struct settings
    {
        // The game's name in UTF-8, in the window's title and as its folder in %LOCALAPPDATA%, so it can't have a
        // character a folder's name can't, such as a colon.
        std::string name;

        // The window's title in UTF-8, or empty for the name.
        std::string title;

        // As in WindowManager::settings.
        int width         { 1920 };
        int height        { 1080 };
        int design_width  { };
        int design_height { };
        int samples       { 4 };

        SplashScreen::settings splash;

        // Whether the player's settings are saved, rather than only read, such as not while recording a demo reel.
        bool save_settings { true };
    };

    // Makes the game, while the splash screen shows. The application outlives it.
    using game_maker = std::function<std::unique_ptr<Game>(Application&)>;

    // Runs the game until its window closes, and gives what main() returns: 0, or 1 after an error, which it shows in a
    // message box and logs.
    [[nodiscard]] static int run(const settings& settings, const game_maker& make_game);

    ~Application();

    // It owns the window and everything drawn into it.
    Application(const Application&)            = delete;
    Application& operator=(const Application&) = delete;

    // The OpenGL functions, with the window's context current.
    [[nodiscard]] const OpenGLFunctions& opengl() const;

    // At the volumes the player chose, which are kept between runs.
    [[nodiscard]] Audio& audio();

    // The player's settings. The application keeps window.fullscreen, volume.master, volume.effects and volume.music in
    // them, and the game can keep its own under other names.
    [[nodiscard]] SettingsFile& player_settings();

    // Writes the player's settings, such as when the player closes a menu that changes them. They are also written when
    // fullscreen changes and when the game ends.
    void save_settings();

    // The folder of the executable, with the game's data beside it, and the one the game writes to.
    [[nodiscard]] const std::filesystem::path& app_directory() const;
    [[nodiscard]] const std::filesystem::path& user_directory() const;

    // As WindowInput::interface_scale(), for a game to load its fonts with.
    [[nodiscard]] float interface_scale() const;

    [[nodiscard]] bool fullscreen() const;

    // Switches the window at the start of the next frame, so this one is drawn at the size it started with. The window
    // stays as it is if it can't switch: fullscreen() tells.
    void request_fullscreen(bool fullscreen);

    // Closes the window after this frame, which ends the game.
    void close();

private:
    // Opens the window, hidden, and loads the splash screen. Throws if the window or a file the splash screen needs can't
    // be made.
    Application(const settings& settings, const platform::AppFolders& folders);

    // The OpenGL functions, once the window's context is current, with the graphics module's loaded too.
    [[nodiscard]] static OpenGLFunctions load_opengl();

    // Shows the window and the splash screen, loads the game behind it, and runs it until the window closes.
    void play(const game_maker& make_game);

    // Fades the logo in while nothing else can be drawn. False if the window was closed meanwhile.
    [[nodiscard]] bool fade_in_splash();

    // One frame of the logo fading in.
    void fade_in_frame();

    // One frame of the game, with the input since the frame before.
    void frame(Game& game);

    // Switches the window for F11, Alt+Enter or a request.
    void switch_fullscreen();

    // How long since the last frame. The clock is read once a frame, and everything that moves is moved on by the time
    // since the last frame, from the splash screen on.
    [[nodiscard]] std::chrono::duration<float> next_frame_time();

    // Into the window at its size now, since while the splash is alone on the screen nothing else sets the viewport,
    // which would stay at the size the window had when the context was made, such as before a fullscreen start.
    void draw_splash();

    // A volume from the player's settings, from 0 to 1.
    [[nodiscard]] float saved_volume(std::string_view name) const;

    settings             m_settings;
    platform::AppFolders m_folders;
    SettingsFile         m_player_settings;

    // Before everything of OpenGL's, which is destroyed while its context is alive.
    platform::WindowManager m_window_manager;

    OpenGLFunctions m_opengl;

    // In Debug builds, OpenGL mistakes are printed as they happen, and break into an attached debugger.
    OpenGLDebugOutput m_debug_output;

    // The splash screen goes up first, with only its own shaders and logo, so there is something to see while
    // everything else loads.
    graphics::opengl::ShaderProgram m_splash_program;
    PipelineState m_overlay_pipeline;
    SplashScreen  m_splash;

    // Opened once the splash screen shows, as that can take a while.
    std::optional<Audio> m_audio;

    // Slow down, pause and step the game, and save pictures of the window, in Debug builds.
    DebugKeys m_debug_keys;

    // The time loading takes lands in the first frame after it, which the splash screen counts towards its minimum
    // time while it still hides the game.
    std::chrono::steady_clock::time_point m_last_frame { std::chrono::steady_clock::now() };

    // The window size and interface scale the game was last set up for. None yet, so the first frame sets them up.
    int   m_applied_width  { };
    int   m_applied_height { };
    float m_applied_scale  { };

    // What the window switches to at the start of the next frame, if the game asked for it.
    std::optional<bool> m_requested_fullscreen;
};
