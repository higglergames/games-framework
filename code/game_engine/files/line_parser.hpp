#pragma once

#include "mathematics/vec3.hpp"

// Reads text one line at a time, for line based file formats such as OBJ and MTL. A derived class handles each
// line in parse_line, and reports problems through fail so they carry the file name and line number.
class LineParser
{
protected:
    explicit LineParser(std::filesystem::path path);
    ~LineParser() = default;

    // Calls parse_line for each line, with any # comment already removed. A comment starts with a # at the start
    // of a line or after a space or tab: one inside a word, as in usemtl Material#1, is part of the word.
    void parse(std::string_view content);

    virtual void parse_line(std::string_view line) = 0;

    // Takes the next word from text, skipping spaces, tabs and carriage returns (so files with Windows line
    // endings work), and removes it from text. Returns an empty view when text has no words left.
    [[nodiscard]] static std::string_view take_word(std::string_view& text);

    // text without spaces, tabs and carriage returns at either end, for values that may contain spaces such as
    // file and material names.
    [[nodiscard]] static std::string_view trim(std::string_view text);

    // The number in text, which must be finite: nan and inf fail like any other text that isn't a number, and so does
    // one too large for a float. One too small for a float, but not for a double, gives the closest float, usually 0.
    [[nodiscard]] float parse_float(std::string_view text) const;

    // The whole number in text, which must fit in Integer.
    template <typename Integer>
    [[nodiscard]] Integer parse_integer(const std::string_view text) const
    {
        if (text.empty())
        {
            fail("A number is missing");
        }

        Integer value { };

        if (const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value); error != std::errc { } || end != text.data() + text.size())
        {
            fail(std::format("'{}' is not a valid whole number", text));
        }

        return value;
    }

    // Takes the next 3 numbers from text.
    [[nodiscard]] math::vec3 take_vec3(std::string_view& text) const;

    [[noreturn]] void fail(std::string_view message) const;

    // Logs a problem that the file is still read past, with the file name and line number as fail gives them.
    void warn(std::string_view message) const;

    [[nodiscard]] const std::filesystem::path& path() const;

    // The line being read, from 1.
    [[nodiscard]] std::size_t line_number() const;

private:
    // Where the line's comment starts, or npos if it has none.
    [[nodiscard]] static std::size_t comment_start(std::string_view line);

    std::filesystem::path m_path;
    std::size_t           m_line_number { };
};
