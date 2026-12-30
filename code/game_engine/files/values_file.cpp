#include "values_file.hpp"
#include "line_parser.hpp"

#include "core/utf8.hpp"

namespace
{
    constexpr std::string_view FILE_VERSION = "1";

    // The most numbers a value has.
    constexpr std::size_t MAXIMUM_NUMBERS = 3;
}

// Reads the file, as ValuesFile describes.
class ValuesFile::Reader final : public LineParser
{
public:
    explicit Reader(const TextFile& file)
        : LineParser(file.path())
    {
        parse(file.content());

        if (!m_has_version)
        {
            fail("The file is empty");
        }
    }

    [[nodiscard]] values take_values()
    {
        return std::move(m_values);
    }

private:
    void parse_line(std::string_view line) override
    {
        const std::string_view name = take_word(line);

        if (name.empty())
        {
            return;
        }

        if (!m_has_version)
        {
            if (name != "version" || trim(line) != FILE_VERSION)
            {
                fail(std::format("The first line isn't 'version {}'", FILE_VERSION));
            }

            m_has_version = true;
            return;
        }

        const auto [added, is_new] = m_values.try_emplace(std::string { name });

        if (!is_new)
        {
            fail(std::format("There is already a value named '{}'", name));
        }

        auto& numbers = added->second.numbers;

        do
        {
            numbers.push_back(parse_float(take_word(line)));
        }
        while (!trim(line).empty());

        if (numbers.size() > MAXIMUM_NUMBERS)
        {
            fail(std::format("'{}' has {} numbers, more than {}", name, numbers.size(), MAXIMUM_NUMBERS));
        }
    }

    bool   m_has_version { };
    values m_values;
};

ValuesFile::ValuesFile(const TextFile& file)
    : m_path(file.path())
    , m_values(Reader { file }.take_values())
{
}

float ValuesFile::number(const std::string_view name) const
{
    return numbers_of(name, 1)[0];
}

core::vec2 ValuesFile::vec2(const std::string_view name) const
{
    const std::vector<float>& numbers = numbers_of(name, 2);

    return { numbers[0], numbers[1] };
}

core::vec3 ValuesFile::vec3(const std::string_view name) const
{
    const std::vector<float>& numbers = numbers_of(name, 3);

    return
    {
        .x = numbers[0],
        .y = numbers[1],
        .z = numbers[2]
    };
}

float ValuesFile::positive(const std::string_view name) const
{
    const float value = number(name);

    if (value <= 0.0f)
    {
        throw std::runtime_error(std::format("'{}' in {} is {}, and must be above 0", name, core::utf8::to_string(m_path), value));
    }

    m_values.find(name)->second.asked_positive = true;

    return value;
}

float ValuesFile::share(const std::string_view name) const
{
    const float value = number(name);

    if (value < 0.0f || value > 1.0f)
    {
        throw std::runtime_error(std::format("'{}' in {} is {}, and must be from 0 to 1", name, core::utf8::to_string(m_path), value));
    }

    m_values.find(name)->second.asked_share = true;

    return value;
}

std::chrono::duration<float> ValuesFile::time(const std::string_view name) const
{
    return std::chrono::duration<float> { positive(name) };
}

camera_pose ValuesFile::pose(const std::string_view position, const std::string_view target) const
{
    const camera_pose pose { .position = vec3(position), .target = vec3(target) };

    if ((pose.position - pose.target).length() <= 0.0f)
    {
        throw std::runtime_error(std::format("'{}' and '{}' in {} are the same place, so the camera has nowhere to look", position, target, core::utf8::to_string(m_path)));
    }

    auto& targets = m_values.find(position)->second.pose_targets;

    if (!std::ranges::contains(targets, target))
    {
        targets.emplace_back(target);
    }

    return pose;
}

void ValuesFile::reload(const TextFile& file)
{
    ValuesFile read { file };

    for (const auto& [name, old] : m_values)
    {
        if (!old.asked)
        {
            continue;
        }

        const auto found = read.m_values.find(name);

        if (found == read.m_values.end())
        {
            throw std::runtime_error(std::format("{} no longer has the value '{}', which the game uses", core::utf8::to_string(m_path), name));
        }

        if (found->second.numbers.size() != old.numbers.size())
        {
            throw std::runtime_error(std::format("'{}' in {} has {} numbers now, and the game uses {}", name, core::utf8::to_string(m_path), found->second.numbers.size(), old.numbers.size()));
        }

        found->second.asked = true;
    }

    read.check_as(m_values);

    m_values = std::move(read.m_values);
}

void ValuesFile::check_as(const values& old_values) const
{
    for (const auto& [name, old] : old_values)
    {
        if (old.asked_positive)
        {
            static_cast<void>(positive(name));
        }

        if (old.asked_share)
        {
            static_cast<void>(share(name));
        }

        for (const std::string& target : old.pose_targets)
        {
            static_cast<void>(pose(name, target));
        }
    }
}

const std::vector<float>& ValuesFile::numbers_of(const std::string_view name, const std::size_t count) const
{
    const auto found = m_values.find(name);

    if (found == m_values.end())
    {
        throw std::runtime_error(std::format("{} has no value '{}'", core::utf8::to_string(m_path), name));
    }

    if (found->second.numbers.size() != count)
    {
        throw std::runtime_error(std::format("'{}' in {} has {} numbers, not {}", name, core::utf8::to_string(m_path), found->second.numbers.size(), count));
    }

    found->second.asked = true;

    return found->second.numbers;
}
