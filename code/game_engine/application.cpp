#include "application.hpp"

#include "opengl/framebuffer.hpp"
#include "opengl/shader_source.hpp"
#include "platforms/log_file.hpp"

#include "core/logger.hpp"
#include "core/utf8.hpp"
#include "graphics/opengl/functions.hpp"

// INFO on laptops with two GPUs, NVIDIA Optimus and AMD switchable graphics start an app on the power-saving
// integrated one unless its exe exports these, which their drivers look up by name when it starts. Their names
// and types are the drivers', so they keep them, and C linkage, which keeps the names as they are in the exe.
extern "C"
{
    __declspec(dllexport) DWORD NvOptimusEnablement                  = 1;
    __declspec(dllexport) int   AmdPowerXpressRequestHighPerformance = 1;
}

namespace
{
    // The longest step the game moves on by in one frame. A frame can last seconds, such as after a debugger's
    // breakpoint, and then the game slows down for that frame rather than jumping past its animations.
    constexpr std::chrono::duration<float> LONGEST_FRAME_STEP { 0.1f };

    // The shortest a frame lasts while another app's window is active, about 30 frames a second. The window still
    // shows, so the game draws on, only no faster than anyone needs to see it.
    constexpr std::chrono::milliseconds BACKGROUND_FRAME_TIME { 33 };

    // The names of the player's settings the application keeps.
    constexpr std::string_view FULLSCREEN_SETTING     = "window.fullscreen";
    constexpr std::string_view VOLUME_SETTING         = "volume.master";
    constexpr std::string_view EFFECTS_VOLUME_SETTING = "volume.effects";
    constexpr std::string_view MUSIC_VOLUME_SETTING   = "volume.music";

    // The UTF-8 text in Windows' UTF-16.
    [[nodiscard]] std::wstring wide(const std::string_view text)
    {
        return core::utf8::to_path(text).wstring();
    }

    // Has the window's events draw frames while the window is moved or resized, for as long as it lives.
    class FrameWhileMoving
    {
    public:
        FrameWhileMoving(platform::WindowEvents& events, std::function<void()> frame)
            : m_events(events)
        {
            m_events.set_frame_while_moving(std::move(frame));
        }

        ~FrameWhileMoving()
        {
            m_events.set_frame_while_moving(nullptr);
        }

        FrameWhileMoving(const FrameWhileMoving&)            = delete;
        FrameWhileMoving& operator=(const FrameWhileMoving&) = delete;

    private:
        platform::WindowEvents& m_events;
    };
}

int Application::run(const settings& settings, const game_maker& make_game)
{
    try
    {
        const platform::AppFolders folders { settings.name };

        platform::LogFile::replace_missing_console(folders.user() / "log.txt");

        // Only now that the log is open.
        if (!folders.problem().empty())
        {
            core::Logger::error("Couldn't make the game's folder in %LOCALAPPDATA% ({}), so it writes beside the app", folders.problem());
        }

        Application application { settings, folders };

        application.play(make_game);
    }
    catch (const std::exception& exception)
    {
        // The box first, so the player is told even if the log line can't be written. The builds without a console would
        // otherwise close without a word.
        MessageBoxW(nullptr, wide(exception.what()).c_str(), wide(settings.name).c_str(), MB_OK | MB_ICONERROR);
        core::Logger::error("{}", exception.what());

        return 1;
    }

    return 0;
}

Application::Application(const settings& settings, const platform::AppFolders& folders)
    : m_settings(settings)
    , m_folders(folders)
    , m_player_settings(folders.user() / "settings.txt")
    , m_window_manager
    {
        {
            .title         = settings.title.empty() ? settings.name : settings.title,
            .width         = settings.width,
            .height        = settings.height,
            .design_width  = settings.design_width,
            .design_height = settings.design_height,
            .samples       = settings.samples
        }
    }
    , m_opengl(load_opengl())
    , m_debug_output(m_opengl)
    , m_overlay_pipeline(PipelineState::overlay_settings())
    , m_splash(folders.app() / "splash" / "logo.png", settings.splash)
    , m_debug_keys(folders.user() / "screenshots")
{
    m_splash.set_viewport_size(m_window_manager.events().width(), m_window_manager.events().height());

    m_splash_program.create();

    graphics::opengl::ShaderStage<graphics::opengl::shader_stage_type::vertex>   vertex_shader;
    graphics::opengl::ShaderStage<graphics::opengl::shader_stage_type::fragment> fragment_shader;

    vertex_shader.create();
    fragment_shader.create();

    // The destructor doesn't run when the constructor throws.
    try
    {
        vertex_shader.compile(ShaderSource { TextFile { folders.app() / "shaders" / "splash.vert" } }.text());
        fragment_shader.compile(ShaderSource { TextFile { folders.app() / "shaders" / "splash.frag" } }.text());
        m_splash_program.link(vertex_shader, fragment_shader);
    }
    catch (...)
    {
        fragment_shader.destroy();
        vertex_shader.destroy();
        m_splash_program.destroy();
        throw;
    }

    fragment_shader.destroy();
    vertex_shader.destroy();
}

Application::~Application()
{
    m_splash_program.destroy();
}

const OpenGLFunctions& Application::opengl() const
{
    return m_opengl;
}

Audio& Application::audio()
{
    return *m_audio;
}

SettingsFile& Application::player_settings()
{
    return m_player_settings;
}

void Application::save_settings()
{
    if (!m_settings.save_settings)
    {
        return;
    }

    m_player_settings.set_float(VOLUME_SETTING, m_audio->volume());
    m_player_settings.set_float(EFFECTS_VOLUME_SETTING, m_audio->sound_volume());
    m_player_settings.set_float(MUSIC_VOLUME_SETTING, m_audio->music_volume());
    m_player_settings.set_bool(FULLSCREEN_SETTING, fullscreen());

    if (m_player_settings.save())
    {
        core::Logger::info("Saved the settings to {}", core::utf8::to_string(m_player_settings.path()));
    }
}

const std::filesystem::path& Application::app_directory() const
{
    return m_folders.app();
}

const std::filesystem::path& Application::user_directory() const
{
    return m_folders.user();
}

float Application::interface_scale() const
{
    return m_window_manager.input().interface_scale();
}

bool Application::fullscreen() const
{
    return m_window_manager.window().fullscreen();
}

void Application::request_fullscreen(const bool fullscreen)
{
    m_requested_fullscreen = fullscreen;
}

void Application::close()
{
    m_window_manager.events().request_close();
}

OpenGLFunctions Application::load_opengl()
{
    const OpenGLFunctions opengl;

    graphics::opengl::Functions::load();

    core::Logger::info("OpenGL {}", reinterpret_cast<const char*>(opengl.get_string(graphics::opengl::GL_VERSION)));
    core::Logger::info("Renderer {}", reinterpret_cast<const char*>(opengl.get_string(graphics::opengl::GL_RENDERER)));

    return opengl;
}

void Application::play(const game_maker& make_game)
{
    // Fullscreen before it shows, so it doesn't show as a window first.
    m_window_manager.window().set_fullscreen(m_player_settings.get_bool(FULLSCREEN_SETTING, false));
    m_window_manager.window().show();

    if (!fade_in_splash())
    {
        return;
    }

    m_audio.emplace(Audio::settings
    {
        .volumes =
        {
            .overall = saved_volume(VOLUME_SETTING),
            .sounds  = saved_volume(EFFECTS_VOLUME_SETTING),
            .music   = saved_volume(MUSIC_VOLUME_SETTING)
        }
    });

    // Here rather than a member, so it goes before everything it uses.
    const std::unique_ptr<Game> game = make_game(*this);

    // Everything is loaded, so the splash screen can fade out into the game once it has been up long enough.
    m_splash.finish_loading();

    {
        const FrameWhileMoving frames { m_window_manager.events(), [&] { frame(*game); } };

        while (m_window_manager.events().process(BACKGROUND_FRAME_TIME))
        {
            frame(*game);
        }
    }

    save_settings();
}

bool Application::fade_in_splash()
{
    const FrameWhileMoving frames { m_window_manager.events(), [this] { fade_in_frame(); } };

    while (m_splash.phase() == SplashPhase::FadingIn)
    {
        if (!m_window_manager.events().process(BACKGROUND_FRAME_TIME))
        {
            return false;
        }

        fade_in_frame();
    }

    return true;
}

void Application::fade_in_frame()
{
    m_splash.set_viewport_size(m_window_manager.events().width(), m_window_manager.events().height());
    m_splash.update(m_window_manager.input(), next_frame_time());

    draw_splash();

    m_window_manager.context().swap_buffers();
}

void Application::frame(Game& game)
{
    const auto& events = m_window_manager.events();
    auto&       input  = m_window_manager.input();

    // Silent while another app's window is active, without changing the volumes the player chose.
    m_audio->set_muted(!events.active());

    const std::chrono::duration<float> elapsed = next_frame_time();

    switch_fullscreen();

    // Against the window's size now, so a switch made above, such as for F11, is set up for in this same frame,
    // which draws into the window at its new size.
    if (events.width() != m_applied_width || events.height() != m_applied_height || input.interface_scale() != m_applied_scale)
    {
        game.resize(events.width(), events.height(), input.interface_scale());
        m_splash.set_viewport_size(events.width(), events.height());

        m_applied_width  = events.width();
        m_applied_height = events.height();
        m_applied_scale  = input.interface_scale();
    }

    // While the splash screen hides the game, it takes the input, and the game stands still. Once it fades out, the game
    // is already running behind it. The splash screen takes the whole time, as the time spent loading counts towards
    // its minimum.
    const bool hidden = m_splash.covers_window();

    m_splash.update(input, elapsed);

    if (!hidden)
    {
        game.update(input, m_debug_keys.update(input, std::min(elapsed, LONGEST_FRAME_STEP)));
        game.draw();
    }

    if (hidden || !m_splash.finished())
    {
        draw_splash();
    }

    m_debug_keys.finish_frame(m_opengl, events.width(), events.height());

    m_window_manager.context().swap_buffers();
}

void Application::switch_fullscreen()
{
    platform::WindowInput& input = m_window_manager.input();

    const std::optional<bool> requested = std::exchange(m_requested_fullscreen, std::nullopt);

    // At any time, as in most games. The Enter of Alt+Enter is used up, so it doesn't also submit a text field or skip
    // the splash screen.
    const bool alt_enter = input.is_key_down(platform::Key::Alt) && input.was_key_pressed(platform::Key::Enter);

    if (alt_enter)
    {
        input.consume_key_press(platform::Key::Enter);
    }

    if (input.was_key_pressed(platform::Key::F11) || alt_enter)
    {
        m_window_manager.window().set_fullscreen(!fullscreen());
    }
    else if (requested)
    {
        m_window_manager.window().set_fullscreen(*requested);
    }
    else
    {
        return;
    }

    save_settings();
}

std::chrono::duration<float> Application::next_frame_time()
{
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

    return now - std::exchange(m_last_frame, now);
}

void Application::draw_splash()
{
    Framebuffer::bind_window(m_opengl, m_window_manager.events().width(), m_window_manager.events().height());

    m_overlay_pipeline.apply();
    m_splash_program.bind();
    m_splash.draw();
}

float Application::saved_volume(const std::string_view name) const
{
    return std::clamp(m_player_settings.get_float(name, 1.0f), 0.0f, 1.0f);
}
