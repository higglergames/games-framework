#include "settings_file.hpp"

namespace
{
    constexpr std::string_view WHITESPACE = " \t\r";

    std::string_view trim(const std::string_view text)
    {
        const std::size_t first = text.find_first_not_of(WHITESPACE);

        if (first == std::string_view::npos)
        {
            return { };
        }

        return text.substr(first, text.find_last_not_of(WHITESPACE) - first + 1);
    }
}

SettingsFile::SettingsFile(std::filesystem::path path)
    : m_path(std::move(path))
{
    std::ifstream file { m_path, std::ios::binary };

    if (!file)
    {
        return;
    }

    std::string line;
    std::size_t line_number = 0;

    while (std::getline(file, line))
    {
        ++line_number;

        const std::string_view text = trim(std::string_view { line }.substr(0, line.find('#')));

        if (text.empty())
        {
            continue;
        }

        const std::size_t      space = text.find_first_of(WHITESPACE);
        const std::string_view value = space == std::string_view::npos ? std::string_view { } : trim(text.substr(space));

        if (value.empty())
        {
            std::println(stderr, "{}:{}: skipped a setting with no value", m_path.string(), line_number);
            continue;
        }

        m_values.insert_or_assign(std::string { text.substr(0, space) }, std::string { value });
    }
}

float SettingsFile::get_float(const std::string_view name, const float fallback) const
{
    const auto found = m_values.find(name);

    if (found == m_values.end())
    {
        return fallback;
    }

    const std::string& text  = found->second;
    float              value = 0.0f;

    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);

    if (error != std::errc { } || end != text.data() + text.size() || !std::isfinite(value))
    {
        std::println(stderr, "{}: the setting {} isn't a number: {}", m_path.string(), name, text);
        return fallback;
    }

    return value;
}

bool SettingsFile::get_bool(const std::string_view name, const bool fallback) const
{
    const auto found = m_values.find(name);

    if (found == m_values.end())
    {
        return fallback;
    }

    const std::string_view text = found->second;

    if (text == "true" || text == "1")
    {
        return true;
    }

    if (text == "false" || text == "0")
    {
        return false;
    }

    std::println(stderr, "{}: the setting {} isn't true or false: {}", m_path.string(), name, text);
    return fallback;
}

void SettingsFile::set_bool(const std::string_view name, const bool value)
{
    m_values.insert_or_assign(std::string { name }, value ? "true" : "false");
}

void SettingsFile::set_float(const std::string_view name, const float value)
{
    m_values.insert_or_assign(std::string { name }, std::format("{}", value));
}

bool SettingsFile::save() const
{
    std::filesystem::path temporary = m_path;
    temporary += ".tmp";

    try
    {
        if (m_path.has_parent_path())
        {
            std::filesystem::create_directories(m_path.parent_path());
        }

        {
            std::ofstream file { temporary, std::ios::binary | std::ios::trunc };

            file << "# Games Framework settings\n";

            for (const auto& [name, value] : m_values)
            {
                file << name << ' ' << value << '\n';
            }

            file.close();

            if (!file)
            {
                throw std::runtime_error("couldn't write it");
            }
        }

        std::filesystem::rename(temporary, m_path);
    }
    catch (const std::exception& exception)
    {
        std::println(stderr, "Couldn't save the settings to {}: {}", m_path.string(), exception.what());
        return false;
    }

    return true;
}

const std::filesystem::path& SettingsFile::path() const
{
    return m_path;
}
