#pragma once

namespace platform
{
    class UserLanguage
    {
    public:
        [[nodiscard]] static std::string code_of(LANGID language);

        [[nodiscard]] static std::string code();

        UserLanguage() = delete;
    };
}
