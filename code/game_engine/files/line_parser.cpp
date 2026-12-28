#include "line_parser.hpp"

#include "core/logger.hpp"
#include "core/utf8.hpp"

constexpr std::string_view SEPARATORS = " \t\r";

LineParser::LineParser(std::filesystem::path path)
    : m_path(std::move(path))
{
}

void LineParser::parse(std::string_view content)
{
    m_line_number = 0;

    while (!content.empty())
    {
        const std::size_t line_end = content.find('\n');
        const std::string_view line = content.substr(0, line_end);

        ++m_line_number;
        parse_line(line.substr(0, comment_start(line)));

        content = line_end == std::string_view::npos ? std::string_view { } : content.substr(line_end + 1);
    }
}

std::size_t LineParser::comment_start(const std::string_view line)
{
    for (std::size_t hash = line.find('#'); hash != std::string_view::npos; hash = line.find('#', hash + 1))
    {
        if (hash == 0 || SEPARATORS.contains(line[hash - 1]))
        {
            return hash;
        }
    }

    return std::string_view::npos;
}

std::string_view LineParser::take_word(std::string_view& text)
{
    const std::size_t start = text.find_first_not_of(SEPARATORS);

    if (start == std::string_view::npos)
    {
        text = { };
        return { };
    }

    const std::size_t end = text.find_first_of(SEPARATORS, start);

    const std::string_view word = text.substr(start, end - start);
    text = end == std::string_view::npos ? std::string_view { } : text.substr(end);

    return word;
}

std::string_view LineParser::trim(const std::string_view text)
{
    const std::size_t start = text.find_first_not_of(SEPARATORS);

    if (start == std::string_view::npos)
    {
        return { };
    }

    return text.substr(start, text.find_last_not_of(SEPARATORS) - start + 1);
}

float LineParser::parse_float(const std::string_view text) const
{
    if (text.empty())
    {
        fail("A number is missing");
    }

    const char* const text_end = text.data() + text.size();

    float value { };

    auto [end, error] = std::from_chars(text.data(), text_end, value);

    // Out of range is also what a number too small for a float gives, such as 1e-60, which programs that write out
    // doubles can produce. It is read as the closest float, which is 0 or the smallest there is.
    if (error == std::errc::result_out_of_range)
    {
        double precise { };

        if (std::from_chars(text.data(), text_end, precise).ec == std::errc { } && std::abs(precise) < 1.0)
        {
            value = static_cast<float>(precise);
            error = std::errc { };
        }
    }

    if (error != std::errc { } || end != text_end)
    {
        fail(std::format("'{}' is not a valid number", text));
    }

    // from_chars also reads nan and inf, which no format here has a use for. They would pass checks such as
    // "more than 0", then break orderings and sums later on.
    if (!std::isfinite(value))
    {
        fail(std::format("'{}' is not a finite number", text));
    }

    return value;
}

core::vec3 LineParser::take_vec3(std::string_view& text) const
{
    const auto x = parse_float(take_word(text));
    const auto y = parse_float(take_word(text));
    const auto z = parse_float(take_word(text));

    return { x, y, z };
}

void LineParser::fail(const std::string_view message) const
{
    throw std::runtime_error(std::format("{} (line {}): {}", core::utf8::to_string(m_path), m_line_number, message));
}

void LineParser::warn(const std::string_view message) const
{
    core::Logger::error("{} (line {}): {}", core::utf8::to_string(m_path), m_line_number, message);
}

const std::filesystem::path& LineParser::path() const
{
    return m_path;
}

std::size_t LineParser::line_number() const
{
    return m_line_number;
}
