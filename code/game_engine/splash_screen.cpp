#include "splash_screen.hpp"

#include "binary_file.hpp"
#include "png_file.hpp"
#include "graphics/opengl/commands.hpp"

// Two triangles.
constexpr graphics::opengl::GLsize QUAD_VERTICES = 6;

namespace
{
    Texture load_logo(const OpenGLFunctions& opengl, const std::filesystem::path& logo_path)
    {
        const PngFile file { BinaryFile { logo_path } };
        const Image&  image = file.image();

        return Texture { opengl, { .width = image.width(), .height = image.height(), .format = TextureFormat::Srgb8Alpha8, .mipmaps = true }, image.pixels() };
    }
}

SplashScreen::SplashScreen(const OpenGLFunctions& opengl, const std::filesystem::path& logo_path, const settings& settings)
    : m_settings(settings)
    , m_started(std::chrono::steady_clock::now())
    , m_last_update(m_started)
    , m_logo_opacity(0.0f, 1.0f, { .duration = settings.fade_in, .easing = settings.easing })
    , m_opacity(1.0f, 0.0f, { .duration = settings.fade_out, .easing = settings.easing })
    , m_logo(load_logo(opengl, logo_path))
    , m_sampler(opengl, { .filter = TextureFilter::Linear, .wrap = TextureWrap::ClampToEdge })
    , m_splash_buffer(ShaderBindings::SPLASH_BLOCK)
{
    // The splash draws without vertex buffers, but OpenGL still needs a vertex array bound to draw.
    m_vertex_array.create();
}

SplashScreen::~SplashScreen()
{
    m_vertex_array.destroy();
}

void SplashScreen::set_viewport_size(const int width, const int height)
{
    m_viewport_width  = std::max(width, 1);
    m_viewport_height = std::max(height, 1);
}

void SplashScreen::finish_loading()
{
    m_loaded = true;
}

void SplashScreen::update(const platform::WindowInput& input)
{
    const auto                         now     = std::chrono::steady_clock::now();
    const std::chrono::duration<float> elapsed = now - m_last_update;

    m_last_update = now;

    switch (m_phase)
    {
        case SplashPhase::FadingIn:
            m_logo_opacity.update(elapsed);

            if (m_logo_opacity.finished())
            {
                m_phase = SplashPhase::Showing;
            }
            break;

        case SplashPhase::Showing:
        {
            const bool skipped = input.was_key_pressed(platform::Key::Escape) || input.was_key_pressed(platform::Key::Enter) || input.was_mouse_button_pressed(platform::MouseButton::Left);

            if (m_loaded && (skipped || now - m_started >= m_settings.minimum_time))
            {
                m_phase = SplashPhase::FadingOut;
            }
            break;
        }

        case SplashPhase::FadingOut:
            m_opacity.update(elapsed);

            if (m_opacity.finished())
            {
                m_phase = SplashPhase::Finished;
            }
            break;

        case SplashPhase::Finished:
            break;
    }
}

SplashPhase SplashScreen::phase() const
{
    return m_phase;
}

bool SplashScreen::covers_window() const
{
    return m_phase == SplashPhase::FadingIn || m_phase == SplashPhase::Showing;
}

bool SplashScreen::finished() const
{
    return m_phase == SplashPhase::Finished;
}

void SplashScreen::draw() const
{
    if (m_phase == SplashPhase::Finished)
    {
        return;
    }

    // The background and the logo fade out together, and before that the logo fades in over the background.
    const float opacity      = m_opacity.value();
    const float logo_opacity = m_logo_opacity.value();

    const core::vec2 viewport { static_cast<float>(m_viewport_width), static_cast<float>(m_viewport_height) };

    // Shrunk to fit if it is too large, never grown, and centred on whole pixels.
    const core::vec2 logo_size { static_cast<float>(m_logo.width()), static_cast<float>(m_logo.height()) };

    const float scale = std::min({ 1.0f, viewport.x * m_settings.largest_share / logo_size.x, viewport.y * m_settings.largest_share / logo_size.y });

    const core::vec2 size { std::round(logo_size.x * scale), std::round(logo_size.y * scale) };
    const core::vec2 corner { std::round((viewport.x - size.x) / 2.0f), std::round((viewport.y - size.y) / 2.0f) };

    m_logo.bind(ShaderBindings::SPLASH_LOGO_UNIT);
    m_sampler.bind(ShaderBindings::SPLASH_LOGO_UNIT);
    m_vertex_array.bind();

    draw_quad({ 0.0f, 0.0f }, viewport, m_settings.background, opacity, false);
    draw_quad(corner, corner + size, { 1.0f, 1.0f, 1.0f }, opacity * logo_opacity, true);
}

void SplashScreen::draw_quad(const core::vec2& minimum, const core::vec2& maximum, const core::rgb& color, const float opacity, const bool textured) const
{
    // From pixels down from the top left corner to -1 to 1 with y going up.
    const auto x = [this](const float pixels) { return pixels / static_cast<float>(m_viewport_width) * 2.0f - 1.0f; };
    const auto y = [this](const float pixels) { return 1.0f - pixels / static_cast<float>(m_viewport_height) * 2.0f; };

    m_splash_buffer.set(
    {
        .rectangle = { x(minimum.x), y(minimum.y), x(maximum.x), y(maximum.y) },
        .color     = { color.r, color.g, color.b, opacity },
        .textured  = textured ? 1 : 0
    });

    graphics::opengl::Commands::draw_vertices(graphics::opengl::command_primitive::triangles, 0, QUAD_VERTICES);
}
