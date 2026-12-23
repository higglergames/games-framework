#pragma once

#include "font_atlas.hpp"
#include "interface_screen.hpp"
#include "sprite_atlas.hpp"
#include "controls/button.hpp"
#include "controls/layout_group.hpp"
#include "files/interface_file.hpp"

// A game's interface made from an InterfaceFile: its fonts, and its screens with their controls. The file says how
// it all looks, and the game what the controls do.
//
//     InterfaceLayout layout { opengl, InterfaceFile { TextFile { path } }, atlas, { .fonts_directory = fonts, .cache_directory = cache, .interface_scale = scale } };
//
//     InterfaceScreen& menu = layout.screen("menu");
//     menu.find<Button>("easy").on_click([this] { start(Difficulty::Easy); });
class InterfaceLayout
{
public:
    struct settings
    {
        // Where the file's fonts are.
        std::filesystem::path fonts_directory;

        // Where the fonts' atlases are kept, one for each font, size and set of characters, so later starts
        // don't make them again. Each is for the last interface scale it was used at.
        std::filesystem::path cache_directory;

        // As WindowInput::interface_scale() gives it.
        float interface_scale { 1.0f };

        // The texts the file names, which must outlive the layout, or null if it names none. The fonts hold all their
        // characters, so a font without one of them throws.
        const LanguageTexts* texts { };
    };

    // The OpenGL functions and the atlas must outlive it. Throws if a font can't be read, or the atlas has no sprite
    // the file names, saying on which line.
    InterfaceLayout(const OpenGLFunctions& opengl, const InterfaceFile& file, const SpriteAtlas& atlas, const settings& settings);

    // Its controls refer to its fonts, so it stays where it is made.
    InterfaceLayout(const InterfaceLayout&)            = delete;
    InterfaceLayout& operator=(const InterfaceLayout&) = delete;

    // The screen with the name. Throws if there is none.
    [[nodiscard]] InterfaceScreen& screen(std::string_view name);

    // The file's font or color with the name, for what the game draws or changes itself, such as a banner's text. The
    // font stays in the same place when the scale changes. They throw if there is none.
    [[nodiscard]] const FontAtlas& font(std::string_view name) const;
    [[nodiscard]] const core::rgb& color(std::string_view name) const;

    // Changes the interface to the file as it is now, such as when a FileWatcher sees it saved. The controls the game has
    // found stay the same objects, with their actions and looks, and so do those it added itself: only what the file says
    // changes. A text, sprite or color the game gave a control itself stays until the file's own changes. Update a
    // screen before drawing it again. Not while a screen updates, such as in a button's action.
    //
    // Throws, changing nothing, if a font or sprite is missing, or something the game uses is gone: a screen, or a
    // control it has found, which can't become another kind either. Fonts and colors gone from the file stay.
    void reload(const InterfaceFile& file);

    // Shows the texts the file names from texts, such as when the player chooses another language, and makes the fonts with
    // their characters. It is otherwise as reload: a text the game gave a control itself is the game's to change. The
    // texts must outlive the layout. Those before must still be there, unless they are the same object with other texts.
    void set_texts(const LanguageTexts& texts);

    // Makes the fonts again for another interface scale, and the controls lay their text out again from them. Nothing
    // changes for the scale it has.
    void set_interface_scale(float interface_scale);

private:
    struct font_in_use
    {
        std::filesystem::path path;
        float                 size { };

        // Those it holds, as FontAtlas::settings has them.
        std::u32string characters;

        // Made again in place for another scale, so pointers to it stay good.
        std::optional<FontAtlas> atlas;
    };

    using fonts    = std::map<std::string, font_in_use, std::less<>>;
    using controls = std::vector<InterfaceFile::control>;

    void make_font(font_in_use& font) const;

    // Throws if the atlas is missing a sprite the file names.
    void check_sprites(const InterfaceFile& file) const;

    // Throws if something the game uses isn't in the file.
    void check_in_use(const InterfaceFile& file) const;

    // Changes the interface to the file, with the texts it names from texts, which can be null.
    void change_to(InterfaceFile file, const LanguageTexts* texts);

    // Takes the file's fonts, with the characters of the texts, colors and styles. Throws, changing nothing, if a font
    // can't be read or has no glyph for one of the characters.
    void take_definitions(const InterfaceFile& file, const LanguageTexts* texts);

    // Puts the controls the file describes in the screen, those it had again where they are still there.
    void fill(InterfaceScreen& screen, const controls& described, const controls& described_before) const;

    // The font's atlas, or nothing without a name.
    [[nodiscard]] const FontAtlas* font_or_none(std::string_view name) const;

    // The control described, with those in it, named in the screen: the one it had, if it is the same kind, changed as
    // the file did, or else a new one.
    [[nodiscard]] std::unique_ptr<Control> build(InterfaceScreen& screen, const InterfaceFile::control& described, const controls& described_before, InterfaceScreen::released_controls& released) const;

    // A new control, without any in it.
    [[nodiscard]] std::unique_ptr<Control> make(const InterfaceFile::control& described) const;

    // Changes the control from what the file said before to what it says now.
    void change(Control& control, const InterfaceFile::control& before, const InterfaceFile::control& now) const;

    [[nodiscard]] LayoutGroup::settings group_settings(const InterfaceFile::control& described) const;

    const OpenGLFunctions& m_opengl;
    const SpriteAtlas&     m_atlas;
    settings               m_settings;

    // The file as last read, to know what changes in it.
    InterfaceFile m_file;

    std::map<std::string, core::rgb, std::less<>>     m_colors;
    std::map<std::string, Button::style, std::less<>> m_button_styles;

    // Maps, whose fonts and screens never move, and the fonts before the controls that use them.
    fonts                                               m_fonts;
    std::map<std::string, InterfaceScreen, std::less<>> m_screens;
};
