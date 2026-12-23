#pragma once

#include "font_atlas.hpp"

// The font the interface's text is drawn with, fonts/default.ttf beside the app, filled at the text's size on the
// screen. The app still runs without one, so a fresh checkout works before a font is added.
//
// Its atlas is kept in the cache folder so later starts at the same interface scale don't read the font again. It is
// made again in the same place when the interface scale changes, so pointers to it stay good, and the controls and
// text layouts lay their text out again from it.
class InterfaceFont
{
public:
    // Makes the atlas for the interface scale, if there is a font. The OpenGL functions must outlive it.
    InterfaceFont(const OpenGLFunctions& opengl, const std::filesystem::path& app_directory, const std::filesystem::path& cache_directory, float interface_scale);

    // Pointers to its atlas are kept, so it stays where it is made.
    InterfaceFont(const InterfaceFont&)            = delete;
    InterfaceFont& operator=(const InterfaceFont&) = delete;

    // The atlas, or nothing without a font.
    [[nodiscard]] const FontAtlas* atlas() const;

    // Makes the atlas again for another interface scale. Nothing changes for the scale it has, or without a font.
    void set_interface_scale(float interface_scale);

private:
    void make(float interface_scale);

    const OpenGLFunctions& m_opengl;

    std::filesystem::path m_font_path;
    std::filesystem::path m_cache_directory;

    std::optional<FontAtlas> m_atlas;
};
