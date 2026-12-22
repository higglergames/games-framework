#include "interface_font.hpp"

#include "logger.hpp"
#include "utf8.hpp"
#include "files/binary_file.hpp"

namespace
{
    // The text's size, in interface pixels.
    constexpr float FONT_SIZE = 20.0f;
}

InterfaceFont::InterfaceFont(const OpenGLFunctions& opengl, const std::filesystem::path& app_directory, const std::filesystem::path& cache_directory, const float display_scale)
    : m_opengl(opengl)
    , m_font_path(app_directory / "fonts" / "default.ttf")
    , m_cache_directory(cache_directory)
{
    if (exists(m_font_path))
    {
        make(display_scale);
    }
    else
    {
        Logger::info("No font at {}, so there will be no text", Utf8::from_path(m_font_path));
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

    // Made from the font's name as a path, not as text, so any character in it is kept.
    std::filesystem::path cache_name = m_font_path.stem();

    cache_name += std::format("_{}px.png", settings.pixel_size * display_scale);

    const std::filesystem::path cache_path = m_cache_directory / cache_name;

    m_atlas.emplace(m_opengl, BinaryFile { m_font_path }, settings, cache_path);

    if (m_atlas->loaded_from_cache())
    {
        Logger::info("Loaded the atlas of font {} from {}", Utf8::from_path(m_font_path), Utf8::from_path(cache_path));
    }
    else
    {
        Logger::info("Made the atlas of font {} at a display scale of {:g}", Utf8::from_path(m_font_path), display_scale);
    }
}
