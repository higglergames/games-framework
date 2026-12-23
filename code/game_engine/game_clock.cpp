#include "game_clock.hpp"

void GameClock::slow_down()
{
    m_speed = std::max(m_speed * 0.5f, SLOWEST);
}

void GameClock::speed_up()
{
    m_speed = std::min(m_speed * 2.0f, 1.0f);
}

void GameClock::toggle_pause()
{
    m_paused = !m_paused;
}

void GameClock::step()
{
    m_paused  = true;
    m_stepped = true;
}

std::chrono::duration<float> GameClock::advance(const std::chrono::duration<float> elapsed)
{
    assert(elapsed.count() >= 0.0f && "time doesn't go back");

    const bool stepped = std::exchange(m_stepped, false);

    if (!m_paused)
    {
        return elapsed * m_speed;
    }

    return stepped ? STEP * m_speed : std::chrono::duration<float>::zero();
}

float GameClock::speed() const
{
    return m_speed;
}

bool GameClock::paused() const
{
    return m_paused;
}
