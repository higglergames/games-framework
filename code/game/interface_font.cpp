#include "interface_font.hpp"

#include "logger.hpp"
#include "utf8.hpp"
#include "files/binary_file.hpp"

namespace
{
    // The text's size, in interface pixels.
    constexpr float FONT_SIZE = 20.0f;
}

InterfaceFont::InterfaceFont(const OpenGLFunctions& opengl, const std::filesystem::path& app_directory, const std::filesystem::path& cache_directory, const float interface_scale)
    : m_opengl(opengl)
    , m_font_path(app_directory / "fonts" / "default.ttf")
    , m_cache_directory(cache_directory)
{
    if (exists(m_font_path))
    {
        make(interface_scale);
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

void InterfaceFont::set_interface_scale(const float interface_scale)
{
    if (m_atlas && m_atlas->interface_scale() != interface_scale)
    {
        make(interface_scale);
    }
}

void InterfaceFont::make(const float interface_scale)
{
    const FontAtlas::settings settings { .pixel_size = FONT_SIZE, .interface_scale = interface_scale };

    // Made from the font's name as a path, not as text, so any character in it is kept.
    std::filesystem::path cache_name = m_font_path.stem();

    // Without the interface scale, so the atlas made for a new one replaces the one before.
    cache_name += std::format("_{}px.png", settings.pixel_size);

    const std::filesystem::path cache_path = m_cache_directory / cache_name;

    m_atlas.emplace(m_opengl, BinaryFile { m_font_path }, settings, cache_path);

    if (m_atlas->loaded_from_cache())
    {
        Logger::info("Loaded the atlas of font {} from {}", Utf8::from_path(m_font_path), Utf8::from_path(cache_path));
    }
    else
    {
        Logger::info("Made the atlas of font {} at an interface scale of {:g}", Utf8::from_path(m_font_path), interface_scale);
    }
}
