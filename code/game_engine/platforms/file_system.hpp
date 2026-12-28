#pragma once

namespace platform
{
    // The std::filesystem functions the framework uses that can fail, with errors that can be shown. The ones
    // std::filesystem throws have their text and paths in the PC's own code page, which breaks the characters
    // outside ASCII in UTF-8 messages. These throw std::runtime_error with both in UTF-8.
    class FileSystem
    {
    public:
        // Only static functions: there is nothing to create.
        FileSystem() = delete;

        // Whether there is a file or folder at the path. Throws if that can't be told, such as when the drive isn't
        // ready.
        [[nodiscard]] static bool exists(const std::filesystem::path& path);

        // Makes the folder the file goes in, and the ones above it, where they aren't there yet. A bare file name is
        // in the current folder, so nothing is made for it. Throws if a folder couldn't be made.
        static void make_folder_of(const std::filesystem::path& file);

        // Copies the file from one path to the other, replacing the one there. Throws if it couldn't.
        static void copy_file(const std::filesystem::path& from, const std::filesystem::path& to);

        // Whether the file is there and can be read whole: no program has it open to write to it, as while saving it.
        [[nodiscard]] static bool is_settled(const std::filesystem::path& file);
    };
}
