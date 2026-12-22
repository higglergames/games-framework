#include "game.hpp"

#include "logger.hpp"
#include "utf8.hpp"
#include "opengl/framebuffer.hpp"

#include "graphics/opengl/context.hpp"
#include "graphics/opengl/functions.hpp"

namespace
{
    // The longest step the demo moves on by in one frame. A frame can last seconds, such as after a debugger's
    // breakpoint, and then the demo slows down for that frame rather than jumping, or ending a showcase.
    constexpr std::chrono::duration<float> LONGEST_FRAME_STEP { 0.1f };

    // The shortest a frame lasts while another app's window is active, about 20 frames a second. The window still
    // shows, so the game draws on, only no faster than anyone needs to see it.
    constexpr std::chrono::milliseconds BACKGROUND_FRAME_TIME { 50 };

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

Game::Game(const std::filesystem::path& app_directory, const std::filesystem::path& user_directory, const bool showcase)
    : m_app_directory(app_directory)
    , m_user_directory(user_directory)
    , m_showcase(showcase)
    , m_settings(user_directory / "settings.txt")
    , m_window_manager
    {
        {
            .title   = showcase ? L"Games Framework - Showcase" : L"Games Framework",
            .width   = 1920,
            .height  = 1080,
            .samples = 4
        }
    }
    , m_opengl(load_opengl())
    , m_debug_output(m_opengl)
    , m_splash_program(m_opengl, app_directory / "shaders" / "splash.vert", app_directory / "shaders" / "splash.frag")
    , m_overlay_pipeline(Demo::overlay_settings())
    , m_splash(m_opengl, app_directory / "splash" / "logo.png", { })
{
    auto samples = 0;
    graphics::opengl::Context::get_integer(graphics::opengl::context_state::samples, &samples);
    Logger::info("Samples {}", samples);

    m_splash.set_viewport_size(m_window_manager.events().width(), m_window_manager.events().height());
}

void Game::run()
{
    // Fullscreen before it shows, so it doesn't show as a window first.
    m_window_manager.window().set_fullscreen(m_settings.get_bool("window.fullscreen", false));
    m_window_manager.window().show();

    if (!fade_in_splash())
    {
        return;
    }

    // Sound: the volumes the player chose last time.
    Audio audio
    {
        {
            .volumes =
            {
                .overall = saved_volume("volume.master"),
                .sounds  = saved_volume("volume.effects"),
                .music   = saved_volume("volume.music")
            }
        }
    };

    Demo demo { m_opengl, audio, m_app_directory, m_user_directory, m_window_manager.input().display_scale(), m_window_manager.window().fullscreen(), m_showcase };

    // Everything is loaded, so the splash screen can fade out into the demo once it has been up long enough. The
    // music starts under the logo.
    m_splash.finish_loading();
    demo.start_music();

    loop(demo, audio);

    // Also when the app closes with the menu open, such as from Quit.
    if (demo.menu_open())
    {
        save_settings(audio);
    }
}

OpenGLFunctions Game::load_opengl()
{
    const OpenGLFunctions opengl;

    graphics::opengl::Functions::load();

    Logger::info("OpenGL {}", reinterpret_cast<const char*>(opengl.get_string(graphics::opengl::GL_VERSION)));
    Logger::info("Renderer {}", reinterpret_cast<const char*>(opengl.get_string(graphics::opengl::GL_RENDERER)));

    return opengl;
}

bool Game::fade_in_splash()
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

void Game::fade_in_frame()
{
    m_splash.set_viewport_size(m_window_manager.events().width(), m_window_manager.events().height());
    m_splash.update(m_window_manager.input(), next_frame_time(std::chrono::steady_clock::now()));

    draw_splash();

    m_window_manager.context().swap_buffers();
}

void Game::loop(Demo& demo, Audio& audio)
{
    const FrameWhileMoving frames { m_window_manager.events(), [&] { frame(demo, audio); } };

    while (m_window_manager.events().process(BACKGROUND_FRAME_TIME))
    {
        frame(demo, audio);
    }
}

void Game::frame(Demo& demo, Audio& audio)
{
    const platform::WindowEvents& events = m_window_manager.events();
    platform::WindowInput&        input  = m_window_manager.input();

    // Silent while another app's window is active, without changing the volumes the player chose.
    audio.set_muted(!events.active());

    // Read once, so everything in the frame agrees on when it is.
    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    const std::chrono::duration<float>      elapsed = next_frame_time(now);

    // F11 and Alt+Enter switch between fullscreen and a window, at any time, as in most games. The Enter of
    // Alt+Enter is used up, so it doesn't also submit a text field or skip the splash screen.
    const bool alt_enter = input.is_key_down(platform::Key::Alt) && input.was_key_pressed(platform::Key::Enter);

    if (alt_enter)
    {
        input.consume_key_press(platform::Key::Enter);
    }

    if (input.was_key_pressed(platform::Key::F11) || alt_enter)
    {
        set_fullscreen(demo, audio, !m_window_manager.window().fullscreen());
    }
    else if (m_requested_fullscreen)
    {
        set_fullscreen(demo, audio, *m_requested_fullscreen);
    }

    m_requested_fullscreen.reset();

    // Escape opens and closes the options menu, unless it is skipping the splash screen or taking the keyboard
    // away from a text field. The showcase has no menu, so there it quits.
    if (input.was_key_pressed(platform::Key::Escape) && !m_splash.covers_window() && !demo.has_keyboard())
    {
        if (demo.showcase())
        {
            m_window_manager.events().request_close();
            return;
        }

        demo.toggle_menu();
    }

    // Against the window's size now, so a switch made above, such as for F11, is set up for in this same frame,
    // which draws into the window at its new size.
    if (events.width() != m_applied_width || events.height() != m_applied_height || input.display_scale() != m_applied_scale)
    {
        demo.resize(events.width(), events.height(), input.display_scale());
        m_splash.set_viewport_size(events.width(), events.height());

        m_applied_width  = events.width();
        m_applied_height = events.height();
        m_applied_scale  = input.display_scale();
    }

    // While the splash screen hides the demo, it takes the input, and the demo stands still.
    if (m_splash.covers_window())
    {
        m_splash.update(input, elapsed);

        draw_splash();

        m_window_manager.context().swap_buffers();

        // The demo's frame rate is counted from when it shows.
        demo.restart_frame_count(now);
        return;
    }

    // Fading out over the demo, which is already running. The splash screen takes the whole time, as the time
    // spent loading counts towards its minimum.
    m_splash.update(input, elapsed);

    const Demo::requests asked = demo.update(input, now, std::min(elapsed, LONGEST_FRAME_STEP));

    if (asked.close)
    {
        m_window_manager.events().request_close();
    }

    if (asked.fullscreen)
    {
        m_requested_fullscreen = asked.fullscreen;
    }

    if (asked.menu_closed)
    {
        save_settings(audio);
    }

    demo.draw();

    if (!m_splash.finished())
    {
        draw_splash();
    }

    m_window_manager.context().swap_buffers();
}

std::chrono::duration<float> Game::next_frame_time(const std::chrono::steady_clock::time_point now)
{
    const std::chrono::duration<float> elapsed = now - m_last_frame;

    m_last_frame = now;

    return elapsed;
}

void Game::draw_splash()
{
    Framebuffer::bind_window(m_opengl, m_window_manager.events().width(), m_window_manager.events().height());

    m_overlay_pipeline.apply();
    m_splash_program.use();
    m_splash.draw();
}

void Game::set_fullscreen(Demo& demo, const Audio& audio, const bool fullscreen)
{
    m_window_manager.window().set_fullscreen(fullscreen);

    // As the window is, which isn't what was asked for when the switch failed.
    demo.set_fullscreen(m_window_manager.window().fullscreen());
    save_settings(audio);
}

void Game::save_settings(const Audio& audio)
{
    // The showcase is a demo reel, so going fullscreen to record it doesn't change how the app next starts.
    if (m_showcase)
    {
        return;
    }

    m_settings.set_float("volume.master", audio.volume());
    m_settings.set_float("volume.effects", audio.sound_volume());
    m_settings.set_float("volume.music", audio.music_volume());
    m_settings.set_bool("window.fullscreen", m_window_manager.window().fullscreen());

    if (m_settings.save())
    {
        Logger::info("Saved the settings to {}", Utf8::from_path(m_settings.path()));
    }
}

float Game::saved_volume(const std::string_view name) const
{
    return std::clamp(m_settings.get_float(name, 1.0f), 0.0f, 1.0f);
}
