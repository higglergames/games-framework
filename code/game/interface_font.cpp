#include "interface_font.hpp"

#include "binary_file.hpp"

namespace
{
    // The text's size, in interface pixels.
    constexpr float FONT_SIZE = 20.0f;
}

InterfaceFont::InterfaceFont(const OpenGLFunctions& opengl, const std::filesystem::path& app_directory, const float display_scale)
    : m_opengl(opengl)
    , m_font_path(app_directory / "fonts" / "default.ttf")
    , m_cache_directory(app_directory / "cache")
{
    if (exists(m_font_path))
    {
        make(display_scale);
    }
    else
    {
        std::println("No font at {}, so there will be no text", m_font_path.string());
    }
}

const FontAtlas* InterfaceFont::atlas() const
{
    return m_atlas ? &*m_atlas : nullptr;
}

void InterfaceFont::set_display_scale(const float display_scale)
{
    if (m_atlas && m_atlas->display_scale() != display_scale)
    {
        make(display_scale);
    }
}

void InterfaceFont::make(const float display_scale)
{
    const FontAtlas::settings settings { .pixel_size = FONT_SIZE, .display_scale = display_scale };

    const std::filesystem::path cache_path = m_cache_directory / std::format("{}_{}px.png", m_font_path.stem().string(), settings.pixel_size * display_scale);

    m_atlas.emplace(m_opengl, BinaryFile { m_font_path }, settings, cache_path);

    if (m_atlas->loaded_from_cache())
    {
        std::println("Loaded the atlas of font {} from {}", m_font_path.string(), cache_path.string());
    }
    else
    {
        std::println("Made the atlas of font {} at a display scale of {:g}", m_font_path.string(), display_scale);
    }
}
