#pragma once

// The player's settings, such as volumes, kept in a text file between runs: one setting a line, its name and its
// value, with # starting a comment.
//
//     # Games Framework settings
//     volume.master 0.8
//     volume.music 0.35
//     window.fullscreen true
//
// A missing file is no settings yet, and lines that can't be read are skipped, so a damaged file never stops the
// game: those settings take their defaults.
class SettingsFile
{
public:
    // Reads the file, if it is there.
    explicit SettingsFile(std::filesystem::path path);

    // The setting's value, or fallback if it isn't set or isn't a number.
    [[nodiscard]] float get_float(std::string_view name, float fallback) const;

    // The setting's value, true or false, or fallback if it isn't set or is neither. 1 and 0 count too.
    [[nodiscard]] bool get_bool(std::string_view name, bool fallback) const;

    // Names are single words, such as volume.music.
    void set_float(std::string_view name, float value);
    void set_bool(std::string_view name, bool value);

    // Writes the settings, in order of name, making the file's folders if needed. It writes another file first,
    // flushed to the disk, and then puts it in place, so a crash or power cut leaves the old settings or the new
    // ones. Returns false, with a message, if it couldn't, leaving the old file as it was.
    bool save() const;

    [[nodiscard]] const std::filesystem::path& path() const;

private:
    std::filesystem::path m_path;

    // Each setting's value as it is written in the file.
    std::map<std::string, std::string, std::less<>> m_values;
};
