#include "user_language.hpp"

namespace platform
{
    std::string UserLanguage::code()
    {
        return code_of(GetUserDefaultUILanguage());
    }

    std::string UserLanguage::code_of(const LANGID language)
    {
        // The longest that Windows gives, with the 0 at its end.
        std::array<wchar_t, 9> code { };

        const int length = GetLocaleInfoW(MAKELCID(language, SORT_DEFAULT), LOCALE_SISO639LANGNAME, code.data(), static_cast<int>(code.size()));

        if (length == 0)
        {
            return { };
        }

        // Only letters from a to z, so each is one char.
        return code | std::views::take(length - 1) | std::views::transform([](const wchar_t letter) { return static_cast<char>(letter); }) | std::ranges::to<std::string>();
    }
}
