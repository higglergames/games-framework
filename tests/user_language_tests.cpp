#include "user_language_tests.hpp"

#include "platforms/user_language.hpp"

void add_user_language_tests(TestSuite& suite)
{
    suite.add("a Windows language has its code, in any country", []
    {
        check(platform::UserLanguage::code_of(MAKELANGID(LANG_ROMANIAN, SUBLANG_ROMANIAN_ROMANIA)) == "ro", "Romanian");
        check(platform::UserLanguage::code_of(MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_UK)) == "en", "English in the United Kingdom");
        check(platform::UserLanguage::code_of(MAKELANGID(LANG_GERMAN, SUBLANG_GERMAN_AUSTRIAN)) == "de", "German in Austria");
        check(platform::UserLanguage::code_of(MAKELANGID(LANG_PORTUGUESE, SUBLANG_PORTUGUESE_BRAZILIAN)) == "pt", "Portuguese in Brazil");
        check(platform::UserLanguage::code_of(MAKELANGID(LANG_HAWAIIAN, SUBLANG_HAWAIIAN_US)) == "haw", "a code of three letters");
    });

    suite.add("a number that isn't a language has no code", []
    {
        check(platform::UserLanguage::code_of(0x03FF).empty(), "no language");
    });

    suite.add("the user's Windows is in a language", []
    {
        const std::string code = platform::UserLanguage::code();

        check(code.size() == 2 || code.size() == 3, std::format("the code '{}'", code));
        check(std::ranges::all_of(code, [](const char letter) { return letter >= 'a' && letter <= 'z'; }), "only small letters");
    });
}
