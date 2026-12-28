#include "app_folders.hpp"

#include "windows_error.hpp"

#include "core/utf8.hpp"

namespace
{
    // What Windows doesn't allow in a folder's name.
    constexpr std::string_view FORBIDDEN_CHARACTERS = "<>:\"/\\|?*";
}

namespace platform
{
    AppFolders::AppFolders(const std::string_view name)
        : m_app(executable_directory())
        , m_user(m_app)
    {
        // Windows takes a dot or a space off the end, so the folder would have another name.
        if (name.empty() || name.find_first_of(FORBIDDEN_CHARACTERS) != std::string_view::npos || name.ends_with('.') || name.ends_with(' '))
        {
            throw std::runtime_error(std::format("'{}' can't be the app's name: its folder has that name", name));
        }

        PWSTR local_app_data = nullptr;

        const HRESULT found = SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_CREATE, nullptr, &local_app_data);

        std::filesystem::path directory;

        if (SUCCEEDED(found))
        {
            directory = std::filesystem::path { local_app_data } / core::utf8::to_path(name);
        }

        // Freed even when it failed, as the function asks.
        CoTaskMemFree(local_app_data);

        if (directory.empty())
        {
            m_problem = std::format("error {:#010x}", static_cast<std::uint32_t>(found));
            return;
        }

        std::error_code error;

        std::filesystem::create_directories(directory, error);

        if (error)
        {
            m_problem = WindowsError::message(error);
            return;
        }

        m_user = directory;
    }

    const std::filesystem::path& AppFolders::app() const
    {
        return m_app;
    }

    const std::filesystem::path& AppFolders::user() const
    {
        return m_user;
    }

    const std::string& AppFolders::problem() const
    {
        return m_problem;
    }

    std::filesystem::path AppFolders::executable_directory()
    {
        std::wstring path(MAX_PATH, L'\0');

        while (true)
        {
            const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));

            if (length < path.size())
            {
                path.resize(length);
                return std::filesystem::path { path }.parent_path();
            }

            path.resize(path.size() * 2);
        }
    }
}
