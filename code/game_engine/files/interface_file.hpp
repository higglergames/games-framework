#pragma once

#include "language_texts.hpp"
#include "line_parser.hpp"
#include "text_file.hpp"
#include "text_layout.hpp"
#include "controls/layout_group.hpp"
#include "math/rgb.hpp"
#include "core/vec2.hpp"

// How a game's interface looks, read from a text file: its fonts, colors, button styles and screens of controls.
// InterfaceLayout makes the controls from it. The file says only how things look, and the code what they do.
//
//     # Comments start with #, at the start of a line or after a space.
//     version 1
//
//     font   text   poppins.ttf 30
//     color  ink    0.008 0.016 0.036
//
//     button_style  main  ui/button ui/button_hovered ui/button_pressed  border 10  font text  color ink
//
//     screen menu
//         image   logo  ui/logo   at 0.5 0.3
//         panel   menu  ui/panel  at 0.5 0.56  border 18  padding 28  spacing 20  align centre
//             label   title   text  text "Choose"  color ink
//             button  easy    main  text "Easy"    size 380 64
//             button  normal  main  text "Normal"  size 380 64
//         button  quit  main  text "Quit"  at 1 0  pivot 1 0  offset -24 24
//
// Each thing has a name, a single word used once among its kind, or once in its screen for a control. What is used, such
// as a font, comes before what uses it. A control starts 4 spaces further in than the screen, panel, row or column it
// is in. After its name and what is listed here, its properties go in any order:
//
//     font          the file in the fonts folder, the size in interface pixels
//     color         red, green and blue, from 0 to 1, in linear color
//     button_style  its sprites: normal, hovered and pressed. border, padding, font, color
//     image         its sprite. text, font, color, text_at (across and down the sprite, from 0 to 1)
//     label         its font. text, color, size, align (left, centre or right)
//     button        its style. text, size
//     panel         its background sprite. border, row or column (column without either), and as row and column
//     row, column   spacing, padding, align (start, centre, end or stretch), keyboard (Tab and the arrows move through it)
//
// size is the smallest size, across and down. padding is across and down, or one number for both.
//
// text is the text in double quotes, with \n for a new line and \", \# and \\ for those characters, or the name of one of
// the LanguageTexts, such as text menu.easy.
//
// Only a control directly in a screen has a place: its pivot, from 0 to 1 across and down it, goes at a share of the
// window, plus an offset in interface pixels. Both are the middle, 0.5 0.5, unless given. Only it can have keyboard.
class InterfaceFile
{
public:
    struct font
    {
        std::string file;
        float       size { };
    };

    struct button_style
    {
        std::string normal;
        std::string hovered;
        std::string pressed;

        // The font's name, or empty for none.
        std::string font;

        math::rgb   color   { 1.0f, 1.0f, 1.0f };
        core::vec2  padding { 16.0f, 8.0f };
        float       border  { 8.0f };
        std::size_t line    { };
    };

    enum class control_kind
    {
        image,
        label,
        button,
        panel,
        row,
        column
    };

    // A control of a screen. Only what its kind has is set.
    struct control
    {
        control_kind kind { };
        std::string  name;

        std::string sprite;
        std::string font;
        std::string style;
        std::string text;

        // The text's name among the LanguageTexts, or empty if the file has the text itself. Then text is empty until
        // set_texts.
        std::string text_name;

        math::rgb  color       { 1.0f, 1.0f, 1.0f };
        core::vec2 text_centre { 0.5f, 0.5f };

        text_alignment text_align { text_alignment::left };

        // The size of a button without one is the engine's own.
        std::optional<core::vec2> size;

        // For a panel, row or column.
        layout_direction direction { layout_direction::vertical };
        layout_alignment alignment { layout_alignment::start };
        core::vec2       padding   { };
        float            spacing   { 8.0f };
        float            border    { 8.0f };
        bool             keyboard  { };

        // Its place, directly in a screen.
        core::vec2 at     { 0.5f, 0.5f };
        core::vec2 pivot  { 0.5f, 0.5f };
        core::vec2 offset { };

        // In a panel, row or column, in order.
        std::vector<control> controls;

        std::size_t line { };
    };

    // Reads the file. Throws if it has a mistake, saying on which line.
    explicit InterfaceFile(const TextFile& file);

    [[nodiscard]] const std::filesystem::path& path() const;

    // Gives the controls that name a text the one in texts, which can be null if none does. Throws, saying on which line,
    // if there is no text by a name.
    void set_texts(const LanguageTexts* texts);

    // By name.
    [[nodiscard]] const std::map<std::string, font, std::less<>>&                 fonts() const;
    [[nodiscard]] const std::map<std::string, math::rgb, std::less<>>&            colors() const;
    [[nodiscard]] const std::map<std::string, button_style, std::less<>>&         button_styles() const;
    [[nodiscard]] const std::map<std::string, std::vector<control>, std::less<>>& screens() const;

private:
    // As the public one, for the controls and those in them.
    void set_texts(const LanguageTexts* texts, std::vector<control>& controls) const;

    std::filesystem::path m_path;

    std::map<std::string, font, std::less<>>                 m_fonts;
    std::map<std::string, math::rgb, std::less<>>            m_colors;
    std::map<std::string, button_style, std::less<>>         m_button_styles;
    std::map<std::string, std::vector<control>, std::less<>> m_screens;
};
