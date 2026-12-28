#pragma once

// Turns the time that passes into the game's time, which can be slowed down, paused and moved on by one frame, to look at
// a moment of the game, such as an animation too short to follow. DebugKeys does it with keys.
class GameClock
{
public:
    // How much a step moves the game on by at its usual speed: a frame, at 60 a second.
    static constexpr std::chrono::duration<float> STEP { 1.0f / 60.0f };

    // How slow the game goes at the least: a sixteenth of its usual speed.
    static constexpr float SLOWEST = 1.0f / 16.0f;

    // Halves the speed, down to SLOWEST, or doubles it, up to the usual speed.
    void slow_down();
    void speed_up();

    // Stops the game's time, or lets it go on at the speed it had.
    void toggle_pause();

    // Pauses, if it isn't paused, and moves the game on by one STEP at its speed the next time it advances. A slowed
    // down game so moves less in a step.
    void step();

    // The game's time for a frame that took elapsed, 0 or more: call it once a frame, and move the game on by it.
    [[nodiscard]] std::chrono::duration<float> advance(std::chrono::duration<float> elapsed);

    // 1 for the usual speed, 0.5 for half of it. It stays the same while paused.
    [[nodiscard]] float speed() const;
    [[nodiscard]] bool paused() const;

private:
    float m_speed   { 1.0f };
    bool  m_paused  { };
    bool  m_stepped { };
};
