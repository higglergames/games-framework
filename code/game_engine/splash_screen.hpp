#pragma once

#include "tween.hpp"
#include "core/vec2.hpp"
#include "graphics/opengl/vertex_array.hpp"
#include "math/colors.hpp"
#include "opengl/opengl_functions.hpp"
#include "opengl/texture.hpp"
#include "opengl/texture_sampler.hpp"
#include "opengl/uniform_buffer.hpp"
#include "platforms/window_input.hpp"

// Where a SplashScreen is in its showing.
enum class SplashPhase
{
    // The logo fades in over the background.
    FadingIn,

    // The logo is shown whole, while the app loads and until the minimum time has passed.
    Showing,

    // The background and the logo fade out together, showing what is behind them.
    FadingOut,

    // Gone.
    Finished
};

// A logo shown in the middle of the window while the app starts: it fades in, stays while the app loads, and fades
// out into what was loaded. It only needs its own image and shaders, so it can be on the screen before anything
// else is loaded.
//
// Loading happens between frames, so the app shows it fading in first, then loads while the whole logo is on the
// screen, then calls finish_loading() and goes on drawing it over its scene until it has finished.
class SplashScreen
{
public:
    struct settings
    {
        // Behind the logo, in linear color: white, which the logo's dark lettering shows on.
        core::rgb background { math::colors::white };

        std::chrono::duration<float> fade_in { 0.5f };

        // How long from the start until it can fade out, fading in included, so a quick load still shows the logo
        // long enough to see. Skipping cuts it short.
        std::chrono::duration<float> minimum_time { 2.0f };

        std::chrono::duration<float> fade_out { 0.5f };

        // How the fades speed up and slow down.
        Easing easing { Easing::Smoothstep };

        // The largest part of the window's width and height the logo takes. Larger logos are shrunk to fit, and
        // smaller ones are shown at their own size, on whole pixels, so they stay sharp.
        float largest_share { 0.8f };
    };

    // Reads the logo from a PNG file, in sRGB with straight alpha, and starts fading it in. Throws if it can't be
    // read.
    SplashScreen(const OpenGLFunctions& opengl, const std::filesystem::path& logo_path, const settings& settings);
    ~SplashScreen();

    // It owns its texture and buffers, which can't be copied.
    SplashScreen(const SplashScreen&)            = delete;
    SplashScreen& operator=(const SplashScreen&) = delete;

    // The size of the area drawn into, in pixels. Call it when the window changes size.
    void set_viewport_size(int width, int height);

    // Says that everything behind it has loaded, so it can fade out once the minimum time has passed.
    void finish_loading();

    // Moves it on by the time since the last update, to its next phase when it is time. Once loading has
    // finished, Escape, Enter or a left click skips the rest of the minimum time.
    void update(const platform::WindowInput& input, std::chrono::duration<float> elapsed);

    [[nodiscard]] SplashPhase phase() const;

    // Whether it hides the whole window, so nothing behind it needs to be drawn or updated.
    [[nodiscard]] bool covers_window() const;

    [[nodiscard]] bool finished() const;

    // Draws it over the window, with the splash shaders in use and a PipelineState with alpha blending, no depth
    // test and no sRGB framebuffer, as the shaders write sRGB.
    void draw();

private:
    // This matches the std140 uniform block in the splash shaders, as in Renderer.
    struct splash_block
    {
        // The quad's left, top, right and bottom edges, from -1 to 1 with y going up.
        std::array<float, 4> rectangle { };

        // Its color in linear color, and how opaque it is.
        std::array<float, 4> color { };

        // Whether the color is multiplied by the logo's.
        std::int32_t textured { };

        std::array<std::int32_t, 3> padding { };
    };

    static_assert(sizeof(splash_block) == 12 * sizeof(float));

    // Each field's std140 offset in bytes, so swapping two fields of the same size doesn't compile either.
    static_assert(offsetof(splash_block, rectangle) ==  0);
    static_assert(offsetof(splash_block, color)     == 16);
    static_assert(offsetof(splash_block, textured)  == 32);

    // Draws a quad over the rectangle, in pixels from the window's top left corner.
    void draw_quad(const core::vec2& minimum, const core::vec2& maximum, const core::rgb& color, float opacity, bool textured);

    settings m_settings;

    SplashPhase m_phase  { SplashPhase::FadingIn };
    bool        m_loaded { };

    // How long it has been up, which the minimum time counts against.
    std::chrono::duration<float> m_shown { };

    // The logo fading in, then everything fading out.
    Tween<float> m_logo_opacity;
    Tween<float> m_opacity;

    int m_viewport_width  { 1 };
    int m_viewport_height { 1 };

    Texture        m_logo;
    TextureSampler m_sampler;

    // Holds no vertices: the vertex shader makes each quad's corners from gl_VertexID.
    graphics::opengl::VertexArray m_vertex_array;

    UniformBuffer<splash_block> m_splash_buffer;
};
