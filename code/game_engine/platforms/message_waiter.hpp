#pragma once

namespace platform
{
    // Waits for the thread's window messages, or until a time, whichever comes first. A plain timeout is rounded
    // up to the system's timer ticks, often 15.6 ms, so it waits on a high-resolution timer instead, which ends
    // within about a millisecond. Where Windows has none, before Windows 10 version 1803, it uses the timeout.
    class MessageWaiter
    {
    public:
        MessageWaiter();
        ~MessageWaiter();

        MessageWaiter(const MessageWaiter&)            = delete;
        MessageWaiter& operator=(const MessageWaiter&) = delete;

        // Returns when a message comes, including one already waiting, or once the time has passed.
        void wait_until(std::chrono::steady_clock::time_point until) const;

    private:
        // Null where there is no high-resolution timer.
        HANDLE m_timer { };
    };
}
