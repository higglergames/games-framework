#include "user_language.hpp"

namespace platform
{
    std::string UserLanguage::code_of(const LANGID language)
    {
        std::array<wchar_t, 9> code { };

        const auto length = GetLocaleInfoW(MAKELCID(language, SORT_DEFAULT), LOCALE_SISO639LANGNAME, code.data(), static_cast<int>(code.size()));

        if (length == 0)
        {
            return { };
        }

        return code | std::views::take(length - 1) | std::views::transform([](const wchar_t letter) { return static_cast<char>(letter); }) | std::ranges::to<std::string>();
    }

    std::string UserLanguage::code()
    {
        return code_of(GetUserDefaultUILanguage());
    }
}
