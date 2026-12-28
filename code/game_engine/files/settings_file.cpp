#include "settings_file.hpp"

#include "text_file.hpp"
#include "platforms/file_replacer.hpp"
#include "platforms/file_system.hpp"

#include "core/logger.hpp"
#include "core/utf8.hpp"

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
    try
    {
        read(TextFile { m_path }.content());
    }
    catch (const std::runtime_error& error)
    {
        // Only a file that surely isn't there is no settings yet. Any other can't be read, such as while another
        // program holds it.
        std::error_code ignored;

        if (std::filesystem::status(m_path, ignored).type() != std::filesystem::file_type::not_found)
        {
            m_unreadable = true;

            core::Logger::error("{}, so the settings take their defaults, and the file is left as it is", error.what());
        }
    }
}

void SettingsFile::read(const std::string_view content)
{
    std::size_t line_number = 0;

    for (const auto& part : std::views::split(content, '\n'))
    {
        ++line_number;

        const std::string_view line { part };
        const std::string_view text = trim(line.substr(0, line.find('#')));

        if (text.empty())
        {
            continue;
        }

        const std::size_t      space = text.find_first_of(WHITESPACE);
        const std::string_view value = space == std::string_view::npos ? std::string_view { } : trim(text.substr(space));

        if (value.empty())
        {
            core::Logger::error("{}:{}: skipped a setting with no value", core::utf8::to_string(m_path), line_number);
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
        core::Logger::error("{}: the setting {} isn't a number: {}", core::utf8::to_string(m_path), name, text);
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

    core::Logger::error("{}: the setting {} isn't true or false: {}", core::utf8::to_string(m_path), name, text);
    return fallback;
}

std::string SettingsFile::get_text(const std::string_view name, const std::string_view fallback) const
{
    const auto found = m_values.find(name);

    return found != m_values.end() ? found->second : std::string { fallback };
}

void SettingsFile::set_bool(const std::string_view name, const bool value)
{
    m_values.insert_or_assign(std::string { name }, value ? "true" : "false");
}

void SettingsFile::set_float(const std::string_view name, const float value)
{
    m_values.insert_or_assign(std::string { name }, std::format("{}", value));
}

void SettingsFile::set_text(const std::string_view name, const std::string_view value)
{
    if (value.empty() || trim(value) != value || value.find_first_of("\n#") != std::string_view::npos)
    {
        throw std::invalid_argument(std::format("The setting {} can't be '{}': a text can't be empty, start or end with a space, or have a line break or a #", name, value));
    }

    m_values.insert_or_assign(std::string { name }, std::string { value });
}

bool SettingsFile::save() const
{
    if (m_unreadable)
    {
        core::Logger::error("The settings weren't saved to {}, as the ones in it couldn't be read and would be lost", core::utf8::to_string(m_path));
        return false;
    }

    std::string contents = "# The player's settings\n";

    for (const auto& [name, value] : m_values)
    {
        contents += std::format("{} {}\n", name, value);
    }

    try
    {
        platform::FileSystem::make_folder_of(m_path);
        platform::FileReplacer { m_path }.replace(contents);
    }
    catch (const std::exception& exception)
    {
        core::Logger::error("Couldn't save the settings to {}: {}", core::utf8::to_string(m_path), exception.what());
        return false;
    }

    return true;
}

const std::filesystem::path& SettingsFile::path() const
{
    return m_path;
}
