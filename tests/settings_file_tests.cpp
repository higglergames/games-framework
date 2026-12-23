#include "settings_file_tests.hpp"

#include "files/settings_file.hpp"

namespace
{
    // Where the tests save their settings. There is no file there at the start of a test, nor after it.
    class TemporaryPath
    {
    public:
        TemporaryPath()
            : m_path(std::filesystem::temp_directory_path() / "games_framework_settings_test.txt")
        {
            remove();
        }

        ~TemporaryPath()
        {
            remove();
        }

        TemporaryPath(const TemporaryPath&)            = delete;
        TemporaryPath& operator=(const TemporaryPath&) = delete;

        [[nodiscard]] const std::filesystem::path& path() const
        {
            return m_path;
        }

    private:
        void remove() const
        {
            std::error_code ignored;
            std::filesystem::remove(m_path, ignored);
        }

        std::filesystem::path m_path;
    };
}

void add_settings_file_tests(TestSuite& suite)
{
    suite.add("settings are the same when read again", []
    {
        const TemporaryPath file;

        SettingsFile settings { file.path() };

        settings.set_text("language", "ro");
        settings.set_text("player.name", "Ștefan  the \"Great\" \\ 3");
        settings.set_float("volume.master", 0.35f);
        settings.set_bool("window.fullscreen", true);

        check(settings.save(), "saved");

        const SettingsFile again { file.path() };

        check(again.get_text("language", "en") == "ro", "a word");
        check(again.get_text("player.name", "") == "Ștefan  the \"Great\" \\ 3", "a text with spaces and other letters");
        check_equal(again.get_float("volume.master", 1.0f), 0.35f, "a number");
        check(again.get_bool("window.fullscreen", false), "true or false");
    });

    suite.add("a text that isn't set is the fallback", []
    {
        const TemporaryPath file;

        check(SettingsFile { file.path() }.get_text("language", "en") == "en", "the fallback");
    });

    suite.add("a text the settings file can't keep is refused", []
    {
        const TemporaryPath file;

        SettingsFile settings { file.path() };

        settings.set_text("language", "ro");

        for (const std::string_view text : { "", " ro", "ro ", "ro\t", "ro\r", "r\no", "#ro", "ro # en" })
        {
            check_throws([&] { settings.set_text("language", text); }, std::format("'{}'", text));
        }

        check(settings.get_text("language", "en") == "ro", "the one before is kept");
    });
}
