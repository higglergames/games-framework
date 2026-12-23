#include "language_texts_tests.hpp"

#include "files/language_texts.hpp"

namespace
{
    // The text as a file.
    [[nodiscard]] TextFile file_of(const std::string_view text)
    {
        const std::filesystem::path path = std::filesystem::temp_directory_path() / "games_framework_language_test.txt";

        std::ofstream { path, std::ios::binary } << text;

        const TextFile file { path };

        std::filesystem::remove(path);

        return file;
    }

    constexpr std::string_view ENGLISH = "version 1\nmenu.easy Easy # A comment\r\nabout  Made by us.\\nNo \\#1 \\\\o/ \nquit Quit\n";
}

void add_language_texts_tests(TestSuite& suite)
{
    suite.add("texts are read by name", []
    {
        const LanguageTexts texts { file_of(ENGLISH) };

        check_equal(texts.text("menu.easy"), "Easy", "a text before a comment");
        check_equal(texts.text("about"), "Made by us.\nNo #1 \\o/", "a text with a new line, a # and a \\");
        check_throws([&] { static_cast<void>(texts.text("menu.hard")); }, "a name that isn't there");
    });

    suite.add("a text a language doesn't have shows in English", []
    {
        // "Łatwy", as bytes, so this file can be read in any encoding.
        const LanguageTexts texts { file_of(ENGLISH), file_of("version 1\nmenu.easy \xC5\x81" "atwy\n") };

        check_equal(texts.text("menu.easy"), "\xC5\x81" "atwy", "a text it has");
        check_equal(texts.text("quit"), "Quit", "a text it doesn't have");

        const std::u32string characters = texts.characters();

        check(characters.contains(char32_t { 0x141 }), "its letters are among the characters");
        check(characters.contains(U'Q'), "and those of the English texts that show");
        check(!characters.contains(U'E'), "but not those of the English texts that don't");
        check(!characters.contains(U'\n'), "nor a new line");
        check(std::ranges::adjacent_find(characters, std::greater_equal { }) == characters.end(), "each once and in order");
    });

    suite.add("a mistake in a language's file is refused", []
    {
        for (const std::string_view text : { "", "quit Quit\n", "version 2\n", "version 1\nquit\n", "version 1\nquit a\nquit b\n", "version 1\nquit a\\tb\n", "version 1\nquit a\\\n", "version 1\nquit \xA3\n" })
        {
            check_throws([&] { static_cast<void>(LanguageTexts { file_of(text) }); }, std::format("'{}'", text));
        }

        check_throws([] { static_cast<void>(LanguageTexts { file_of(ENGLISH), file_of("version 1\nmenu.hard Trudny\n") }); }, "a name English doesn't have");
    });
}
