#include "values_file_tests.hpp"

#include "files/file_watcher.hpp"
#include "files/values_file.hpp"

namespace
{
    // Longer than FileWatcher waits between two looks at its file.
    constexpr std::chrono::milliseconds LOOK_TIME { 250 };

    // A file of values that is there as long as the test.
    class TemporaryFile
    {
    public:
        explicit TemporaryFile(const std::string_view text)
            : m_path(std::filesystem::temp_directory_path() / "games_framework_values_test.txt")
        {
            write(text);
        }

        ~TemporaryFile()
        {
            std::error_code ignored;
            std::filesystem::remove(m_path, ignored);
        }

        TemporaryFile(const TemporaryFile&)            = delete;
        TemporaryFile& operator=(const TemporaryFile&) = delete;

        void write(const std::string_view text) const
        {
            std::ofstream { m_path, std::ios::binary } << text;
        }

        [[nodiscard]] TextFile read() const
        {
            return TextFile { m_path };
        }

        [[nodiscard]] const std::filesystem::path& path() const
        {
            return m_path;
        }

    private:
        std::filesystem::path m_path;
    };

    constexpr std::string_view VALUES = "version 1\ndrop 0.2 # seconds\noffset 0 -24\ncamera 0 5 8\n";
}

void add_values_file_tests(TestSuite& suite)
{
    suite.add("values are read by name, with 1, 2 or 3 numbers", []
    {
        const ValuesFile values { TemporaryFile { VALUES }.read() };

        check_equal(values.number("drop"), 0.2f, "a number");
        check_equal(values.vec2("offset").y, -24.0f, "a vec2");
        check_equal(values.vec3("camera").z, 8.0f, "a vec3");

        check_throws([&] { static_cast<void>(values.number("dropp")); }, "a name that isn't there");
        check_throws([&] { static_cast<void>(values.number("offset")); }, "two numbers asked for as one");
    });

    suite.add("a mistake in a values file is refused", []
    {
        for (const std::string_view text : { "", "drop 0.2\n", "version 2\n", "version 1\ndrop\n", "version 1\ndrop 1s\n", "version 1\ndrop 1\ndrop 2\n", "version 1\ndrop 1 2 3 4\n" })
        {
            check_throws([&] { static_cast<void>(ValuesFile { TemporaryFile { text }.read() }); }, std::format("'{}'", text));
        }
    });

    suite.add("reading values again keeps the old ones if one in use is gone", []
    {
        const TemporaryFile file { VALUES };
        ValuesFile          values { file.read() };

        static_cast<void>(values.number("drop"));

        file.write("version 1\ndrop 0.5\n");
        values.reload(file.read());
        check_equal(values.number("drop"), 0.5f, "a changed value, though others that weren't asked for are gone");

        file.write("version 1\noffset 1 2\n");
        check_throws([&] { values.reload(file.read()); }, "the value in use is gone");

        file.write("version 1\ndrop 1 2\n");
        check_throws([&] { values.reload(file.read()); }, "the value in use has two numbers");

        check_equal(values.number("drop"), 0.5f, "the old value");
    });

    suite.add("a watcher reads its file again once for each save", []
    {
        const TemporaryFile file { VALUES };
        ValuesFile          values { file.read() };
        int                 reads { };

        static_cast<void>(values.number("drop"));

        FileWatcher watcher { file.path(), [&](const std::filesystem::path& path) { ++reads; values.reload(TextFile { path }); } };

        const auto look = [&watcher] { std::this_thread::sleep_for(LOOK_TIME); watcher.update(); };

        look();
        check_equal(reads, 0, "reads before a save");

        file.write("version 1\ndrop 0.7\n");
        look();
        look();
        check_equal(reads, 1, "reads after a save");
        check_equal(values.number("drop"), 0.7f, "the saved value");

        file.write("version 1\ndrop oops\n");
        look();
        check_equal(values.number("drop"), 0.7f, "the value after a save with a mistake");

        std::filesystem::remove(file.path());
        look();
        check_equal(reads, 2, "reads while the file is gone");

        file.write("version 1\ndrop 0.9\n");
        look();
        check_equal(values.number("drop"), 0.9f, "the value once it is right again");
    });

    suite.add("a watcher waits for a save to finish", []
    {
        const TemporaryFile file { VALUES };
        int                 reads { };

        FileWatcher watcher { file.path(), [&reads](const std::filesystem::path&) { ++reads; } };

        const auto look = [&watcher] { std::this_thread::sleep_for(LOOK_TIME); watcher.update(); };

        // Two saves right after each other can have the same time.
        look();

        {
            std::ofstream writer { file.path(), std::ios::binary };

            writer << "version 1\n" << std::flush;
            look();
            check_equal(reads, 0, "reads while it is written");
        }

        look();
        check_equal(reads, 1, "reads once it is written");
    });

    suite.add("a watcher needs a file that is there", []
    {
        check_throws([] { static_cast<void>(FileWatcher { "no_such_file.txt", [](const std::filesystem::path&) { } }); }, "no file");
    });
}
