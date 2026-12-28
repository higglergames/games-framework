#include "test_suite.hpp"

void check(const bool condition, const std::string_view what)
{
    if (!condition)
    {
        throw CheckFailed { std::string { what } };
    }
}

void check_throws(const std::function<void()>& action, const std::string_view what)
{
    try
    {
        action();
    }
    catch (const CheckFailed&)
    {
        // A check inside the action failed, which isn't the throw asked for.
        throw;
    }
    catch (...)
    {
        return;
    }

    throw CheckFailed { std::format("{}: it did not throw", what) };
}

void TestSuite::add(std::string name, std::function<void()> body)
{
    m_tests.push_back({ .name = std::move(name), .body = std::move(body) });
}

int TestSuite::run() const
{
    // Otherwise Debug shows a box for a failed assert, which ctest would wait for.
    _set_error_mode(_OUT_TO_STDERR);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);

    assert(!m_tests.empty() && "a test suite without tests checks nothing");

    int failed = 0;

    for (const test& test : m_tests)
    {
        if (const std::optional<std::string> failure = failure_of(test))
        {
            ++failed;
            std::println("  FAIL  {}\n        {}", test.name, *failure);
        }
        else
        {
            std::println("  ok    {}", test.name);
        }

        // At once, so the test an assert stops in is the one after the last printed.
        std::fflush(stdout);
    }

    std::println("\n{} of {} passed", m_tests.size() - static_cast<std::size_t>(failed), m_tests.size());

    return failed;
}

std::optional<std::string> TestSuite::failure_of(const test& test)
{
    try
    {
        test.body();
        return std::nullopt;
    }
    catch (const std::exception& error)
    {
        return error.what();
    }
    catch (...)
    {
        return "it threw something that isn't a std::exception";
    }
}
