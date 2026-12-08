#include "splash_screen.hpp"

#include "binary_file.hpp"
#include "commands.hpp"
#include "png_file.hpp"

// The binding points in the splash shaders' layout(binding = ...). Units 0 to 2 hold the shadow map and the font
// and sprite atlases.
constexpr GLuint SPLASH_BINDING = 6;
constexpr GLuint LOGO_UNIT      = 3;

// Two triangles.
constexpr GLsizei QUAD_VERTICES = 6;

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
    , m_phase_started(m_started)
    , m_logo(load_logo(opengl, logo_path))
    , m_sampler(opengl, { .filter = TextureFilter::Linear, .wrap = TextureWrap::ClampToEdge })
    , m_vertex_array(opengl)
    , m_splash_buffer(opengl, SPLASH_BINDING)
{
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
    const auto now = std::chrono::steady_clock::now();

    switch (m_phase)
    {
        case SplashPhase::FadingIn:
            if (now - m_phase_started >= m_settings.fade_in)
            {
                enter(SplashPhase::Showing);
            }
            break;

        case SplashPhase::Showing:
        {
            const bool skipped = input.was_key_pressed(platform::Key::Escape) || input.was_key_pressed(platform::Key::Enter) || input.was_mouse_button_pressed(platform::MouseButton::Left);

            if (m_loaded && (skipped || now - m_started >= m_settings.minimum_time))
            {
                enter(SplashPhase::FadingOut);
            }
            break;
        }

        case SplashPhase::FadingOut:
            if (now - m_phase_started >= m_settings.fade_out)
            {
                enter(SplashPhase::Finished);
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
    const float opacity      = m_phase == SplashPhase::FadingOut ? 1.0f - progress(m_settings.fade_out) : 1.0f;
    const float logo_opacity = m_phase == SplashPhase::FadingIn ? progress(m_settings.fade_in) : 1.0f;

    const math::vec2 viewport { static_cast<float>(m_viewport_width), static_cast<float>(m_viewport_height) };

    // Shrunk to fit if it is too large, never grown, and centred on whole pixels.
    const math::vec2 logo_size { static_cast<float>(m_logo.width()), static_cast<float>(m_logo.height()) };

    const float scale = std::min({ 1.0f, viewport.x * m_settings.largest_share / logo_size.x, viewport.y * m_settings.largest_share / logo_size.y });

    const math::vec2 size { std::round(logo_size.x * scale), std::round(logo_size.y * scale) };
    const math::vec2 corner { std::round((viewport.x - size.x) / 2.0f), std::round((viewport.y - size.y) / 2.0f) };

    m_logo.bind(LOGO_UNIT);
    m_sampler.bind(LOGO_UNIT);
    m_vertex_array.bind();

    draw_quad({ 0.0f, 0.0f }, viewport, m_settings.background, opacity, false);
    draw_quad(corner, corner + size, { 1.0f, 1.0f, 1.0f }, opacity * logo_opacity, true);
}

float SplashScreen::progress(const std::chrono::duration<float> length) const
{
    if (length.count() <= 0.0f)
    {
        return 1.0f;
    }

    const float linear = std::clamp((std::chrono::steady_clock::now() - m_phase_started) / length, 0.0f, 1.0f);

    // Smoothstep: starts and ends gently.
    return linear * linear * (3.0f - 2.0f * linear);
}

void SplashScreen::enter(const SplashPhase phase)
{
    m_phase         = phase;
    m_phase_started = std::chrono::steady_clock::now();
}

void SplashScreen::draw_quad(const math::vec2& minimum, const math::vec2& maximum, const core::rgb& color, const float opacity, const bool textured) const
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

    Commands::draw(Primitive::Triangles, QUAD_VERTICES);
}
