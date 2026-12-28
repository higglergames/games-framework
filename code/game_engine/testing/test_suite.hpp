#pragma once

// Thrown by a failed check. The suite catches it and reports the test as failed.
class CheckFailed final : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

// Fails the test unless the condition holds. what says what is checked, and is all the report shows, so keep it
// different from the test's other checks.
void check(bool condition, std::string_view what);

// Fails the test unless the action throws.
void check_throws(const std::function<void()>& action, std::string_view what);

// Fails the test unless the two values are equal, and reports both. They need == between them and std::format.
template <typename T, typename U>
void check_equal(const T& actual, const U& expected, const std::string_view what)
{
    if (!(actual == expected))
    {
        throw CheckFailed { std::format("{}: got {}, expected {}", what, actual, expected) };
    }
}

// A list of named tests, for a program made with add_test_executable() in test_executable.cmake. Each name says the
// rule it checks, so a failure says what no longer holds.
class TestSuite
{
public:
    // Adds a test, which fails if its body throws, as the checks do.
    void add(std::string name, std::function<void()> body);

    // Runs every test in order, prints how each went, and returns how many failed, for main() to return. A failed
    // assert ends the program with an error, without a box to click away. There must be a test.
    [[nodiscard]] int run() const;

private:
    struct test
    {
        std::string           name;
        std::function<void()> body;
    };

    // What went wrong in the test, or nothing if it passed.
    [[nodiscard]] static std::optional<std::string> failure_of(const test& test);

    std::vector<test> m_tests;
};
