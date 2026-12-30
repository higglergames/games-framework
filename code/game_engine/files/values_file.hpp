#pragma once

#include "camera_pose.hpp"
#include "text_file.hpp"

#include "core/vec2.hpp"
#include "core/vec3.hpp"

// A game's own numbers tuned by eye, such as how long a piece takes to drop or where the camera starts, kept in a text
// file: one a line, its name, then 1, 2 or 3 numbers. It is part of the game, unlike the player's settings in
// SettingsFile, so a mistake in it stops the game.
//
//     # Comments start with #.
//     version 1
//     marks.drop_time  0.2
//     panel.offset     0 -24
//     camera.start     0 5 8
//
// Ask for a value where it is used, rather than keeping it, so a changed one is used at once when a FileWatcher reads
// the file again.
class ValuesFile
{
public:
    // Reads the file. Throws if it has a mistake, saying on which line.
    explicit ValuesFile(const TextFile& file);

    // The value with the name. Each throws if there is none, or it has another count of numbers.
    [[nodiscard]] float      number(std::string_view name) const;
    [[nodiscard]] core::vec2 vec2(std::string_view name) const;
    [[nodiscard]] core::vec3 vec3(std::string_view name) const;

    // A number that must be above 0, such as a speed. Throws as number() does, and if it isn't.
    [[nodiscard]] float positive(std::string_view name) const;

    // A number that must be from 0 to 1, both included, such as an opacity. Throws as number() does, and if it isn't.
    [[nodiscard]] float share(std::string_view name) const;

    // A time in seconds, which must be above 0. Throws as positive() does.
    [[nodiscard]] std::chrono::duration<float> time(std::string_view name) const;

    // Where a camera is and what it looks at, from the 2 values with these names. Throws as vec3() does, and if both
    // are the same place, as the camera would have nowhere to look.
    [[nodiscard]] camera_pose pose(std::string_view position, std::string_view target) const;

    // Takes the values from the file, such as when it was saved again. Throws, keeping the old ones, if it has a
    // mistake, or a value the game has asked for is gone, has another count of numbers or no longer passes the checks of
    // the functions it was asked for with.
    void reload(const TextFile& file);

private:
    struct value
    {
        std::vector<float> numbers;

        // Whether the game has asked for it.
        mutable bool asked { };

        // Whether it has asked for it with positive() or time(), and with share().
        mutable bool asked_positive { };
        mutable bool asked_share    { };

        // The targets it has asked for in a pose() with this as the position.
        mutable std::vector<std::string> pose_targets;
    };

    using values = std::map<std::string, value, std::less<>>;

    class Reader;

    // The value's numbers, which there must be count of.
    [[nodiscard]] const std::vector<float>& numbers_of(std::string_view name, std::size_t count) const;

    // Throws unless the values pass every check the old ones were asked for with.
    void check_as(const values& old_values) const;

    std::filesystem::path m_path;
    values                m_values;
};
