#include "message_waiter.hpp"

namespace platform
{
    MessageWaiter::MessageWaiter()
        : m_timer(CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS))
    {
    }

    MessageWaiter::~MessageWaiter()
    {
        if (m_timer != nullptr)
        {
            CloseHandle(m_timer);
        }
    }

    void MessageWaiter::wait_until(const std::chrono::steady_clock::time_point until) const
    {
        const std::chrono::steady_clock::duration left = until - std::chrono::steady_clock::now();

        if (left <= std::chrono::steady_clock::duration::zero())
        {
            return;
        }

        // In units of 100 ns, negative for a time from now.
        const LARGE_INTEGER due { .QuadPart = -std::max<LONGLONG>(std::chrono::duration_cast<std::chrono::duration<LONGLONG, std::ratio<1, 10'000'000>>>(left).count(), 1) };

        if (m_timer != nullptr && SetWaitableTimer(m_timer, &due, 0, nullptr, nullptr, FALSE) != FALSE)
        {
            MsgWaitForMultipleObjectsEx(1, &m_timer, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
            CancelWaitableTimer(m_timer);
            return;
        }

        MsgWaitForMultipleObjectsEx(0, nullptr, static_cast<DWORD>(std::chrono::ceil<std::chrono::milliseconds>(left).count()), QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    }
}
