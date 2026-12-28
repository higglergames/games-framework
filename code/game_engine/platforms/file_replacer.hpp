#pragma once

namespace platform
{
    // Replaces a file's contents so that it is never left half written: the text goes to another file next to it,
    // path with .tmp added, which is flushed to the disk and then put in place of the old file in one step. A
    // crash or power cut at any point leaves either the old file or the new one.
    class FileReplacer
    {
    public:
        explicit FileReplacer(std::filesystem::path path);

        // Writes contents and puts it in place. Throws, with the reason, if it couldn't, such as when the file is
        // read-only or held open by another program. The old file is then unchanged and the .tmp file is removed.
        void replace(std::string_view contents) const;

        [[nodiscard]] const std::filesystem::path& path() const;

    private:
        // Writes contents to the .tmp file and flushes it to the disk.
        void write_temporary(std::string_view contents) const;

        std::filesystem::path m_path;
        std::filesystem::path m_temporary;
    };
}
