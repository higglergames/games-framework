#include "interface_file_tests.hpp"

#include "files/interface_file.hpp"

namespace
{
    constexpr std::string_view DEFINITIONS =
        "version 1\n"
        "font text poppins.ttf 30\n"
        "color ink 0.25 0.5 1\n"
        "button_style main ui/a ui/b ui/c font text color ink border 10 padding 20 6\n"
        "button_style bare ui/a ui/b ui/c\n"
        "screen menu\n";

    // Reads the text as a file.
    [[nodiscard]] InterfaceFile read(const std::string_view text)
    {
        const std::filesystem::path path = std::filesystem::temp_directory_path() / "games_framework_interface_test.txt";

        std::ofstream { path, std::ios::binary } << text;

        const TextFile file { path };

        std::filesystem::remove(path);

        return InterfaceFile { file };
    }

    // Checks that a line after the definitions, which end at line 6, is refused with the message and its line.
    void check_mistake(const std::string_view lines, const std::size_t line, const std::string_view message)
    {
        try
        {
            static_cast<void>(read(std::format("{}{}", DEFINITIONS, lines)));
        }
        catch (const std::runtime_error& error)
        {
            const std::string_view what = error.what();

            check(what.contains(message) && what.contains(std::format("(line {})", line)), std::format("'{}' says '{}' on line {}, not: {}", lines, message, line, what));
            return;
        }

        check(false, std::format("'{}' is refused", lines));
    }
}

void add_interface_file_tests(TestSuite& suite)
{
    suite.add("an interface file's fonts, colors and styles are read", []
    {
        const InterfaceFile file = read(DEFINITIONS);

        check_equal(file.fonts().at("text").file, "poppins.ttf", "the font's file");
        check_equal(file.fonts().at("text").size, 30.0f, "the font's size");
        check_equal(file.colors().at("ink").g, 0.5f, "the color's green");

        const InterfaceFile::button_style& style = file.button_styles().at("main");

        check_equal(style.hovered, "ui/b", "the hovered sprite");
        check_equal(style.font, "text", "the style's font");
        check_equal(style.border, 10.0f, "the border");
        check_equal(style.padding.x, 20.0f, "the padding across");
        check_equal(style.padding.y, 6.0f, "the padding down");
        check(file.screens().at("menu").empty(), "a screen without controls");
    });

    suite.add("controls go in the panel or row they are indented in", []
    {
        const InterfaceFile file = read(std::format("{}{}", DEFINITIONS,
            "    panel box ui/panel at 0.5 0.25 padding 28 spacing 20 align centre keyboard\r\n"
            "        label title text text \"Say \\\"hi\\\"\\nthere\"\r\n"
            "        row choices\n"
            "            button yes main text \"Yes\" size 380 64\n"
            "\n"
            "        image icon ui/icon # The last in the panel\n"
            "    button quit main text \"Quit\" at 1 0 pivot 1 0 offset -24 24\n"
            "screen other\n"
            "    label title text\n"));

        const std::vector<InterfaceFile::control>& menu = file.screens().at("menu");

        check_equal(menu.size(), std::size_t { 2 }, "controls directly in the screen");
        check_equal(menu[0].controls.size(), std::size_t { 3 }, "controls in the panel");
        check_equal(menu[0].at.y, 0.25f, "the panel's place");
        check_equal(menu[0].padding.y, 28.0f, "one padding for both ways");
        check(menu[0].keyboard, "keyboard");
        check(menu[0].alignment == layout_alignment::centre, "the panel's alignment");
        check_equal(menu[0].controls[0].text, "Say \"hi\"\nthere", "a text with quotes and a new line");
        check(menu[0].controls[1].direction == layout_direction::horizontal, "a row goes across");
        check_equal(menu[0].controls[1].controls.at(0).name, "yes", "the button in the row");
        check_equal(menu[0].controls[1].controls.at(0).size.value().x, 380.0f, "its size");
        check_equal(menu[0].controls[2].name, "icon", "back in the panel after the row");
        check_equal(menu[1].offset.x, -24.0f, "an offset");
        check_equal(file.screens().at("other").at(0).name, "title", "a name used in another screen");
    });

    suite.add("a control can name a text in the player's language", []
    {
        InterfaceFile file = read(std::format("{}{}", DEFINITIONS, "    row a\n        button easy main text menu.easy\n    label b text text \"No \\#1\"\n"));

        const auto easy = [&file]() -> const InterfaceFile::control& { return file.screens().at("menu").at(0).controls.at(0); };

        check_equal(easy().text_name, "menu.easy", "the text's name");
        check_equal(file.screens().at("menu").at(1).text, "No #1", "a text with a #");

        try
        {
            file.set_texts(nullptr);
            check(false, "texts are needed");
        }
        catch (const std::runtime_error& error)
        {
            check(std::string_view { error.what() }.contains("(line 8)"), "the line of the text that is missing");
        }
    });

    suite.add("a mistake in an interface file is reported with its line", []
    {
        check_mistake("    button easy main text \"Easy\" siz 3 4\n", 7, "'siz' isn't one of its properties");
        check_mistake("    button easy green\n", 7, "no button style named 'green'");
        check_mistake("    button easy bare text \"Easy\"\n", 7, "has no font");
        check_mistake("    image logo ui/logo text \"7\"\n", 7, "needs a font");
        check_mistake("    image logo\n", 7, "sprite is missing");
        check_mistake("    label a text\n    label a text\n", 8, "already a control named 'a'");
        check_mistake("    label a text text \"Easy\n", 7, "no closing quote");
        check_mistake("    label a text text\n", 7, "text is missing");
        check_mistake("    label a text text \"a\\t\"\n", 7, "after a \\");
        check_mistake("    label a text text \"a\"color ink\n", 7, "no space");
        check_mistake("    label a text size 3 size 4\n", 7, "not a valid number");
        check_mistake("    label a text size 3 4 size 3 4\n", 7, "given twice");
        check_mistake("    label a text size -3 4\n", 7, "below 0");
        check_mistake("    label a text\n        label b text\n", 8, "further in");
        check_mistake("   label a text\n", 7, "3 spaces in");
        check_mistake("\tlabel a text\n", 7, "not tabs");
        check_mistake("    row a\n        label b text at 0 0\n", 8, "directly in a screen");
        check_mistake("    row a\n        row b keyboard\n", 8, "directly in a screen");
        check_mistake("    row a border 3\n", 7, "'border' isn't one");
        check_mistake("    slider a\n", 7, "Unknown control 'slider'");
        check_mistake("screen menu\n", 7, "already a screen named 'menu'");
        check_mistake("color red 2 0 0\n", 7, "from 0 to 1");
        check_mistake("color red 1 0 0\n    label a text\n", 8, "Only what is in a screen");
        check_mistake("font big poppins.ttf 0\n", 7, "more than 0");
        check_mistake("screen b c\n", 7, "'c' is left over");
        check_throws([] { static_cast<void>(read("screen menu\n")); }, "a file without a version");
        check_throws([] { static_cast<void>(read("# Nothing\n")); }, "an empty file");
    });
}
