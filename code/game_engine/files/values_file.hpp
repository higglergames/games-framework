#pragma once

#include "line_parser.hpp"
#include "text_file.hpp"
#include "core/vec2.hpp"
#include "mathematics/vec3.hpp"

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
    [[nodiscard]] math::vec3 vec3(std::string_view name) const;

    // Takes the values from the file, such as when it was saved again. Throws, keeping the old ones, if it has a
    // mistake, or a value the game has asked for is gone or has another count of numbers.
    void reload(const TextFile& file);

private:
    struct value
    {
        std::vector<float> numbers;

        // Whether the game has asked for it.
        mutable bool asked { };
    };

    using values = std::map<std::string, value, std::less<>>;

    class Reader;

    // The value's numbers, which there must be count of.
    [[nodiscard]] const std::vector<float>& numbers_of(std::string_view name, std::size_t count) const;

    std::filesystem::path m_path;
    values                m_values;
};
