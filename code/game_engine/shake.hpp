#pragma once

// A number that swings around 0 and dies away, such as to shake a card that can't be picked, or to make a piece give
// a little as it lands. Add its offset to a position, a size or an angle. A Tween goes from one value to another; this
// one always comes back to where it was.
//
// It is still until restart(). Then move it on with update() every frame, by the time the frame took.
class Shake
{
public:
    struct settings
    {
        // How long it takes to die away. Above zero.
        std::chrono::duration<float> duration { 0.3f };

        // How far it swings each way at the start, in whatever unit it is added to. The first swing goes to this side
        // of 0, so below 0 it starts the other way.
        float distance { 1.0f };

        // How many times a second it swings there and back. Above 0.
        float speed { 9.0f };
    };

    explicit Shake(const settings& settings);

    // Shakes from the beginning, also when it is still shaking.
    void restart();

    // Moves it on by the time that has passed since the last update, which can't be below zero.
    void update(std::chrono::duration<float> elapsed);

    // How far it is from its place now: never more than the distance, and exactly 0 when it is still.
    [[nodiscard]] float offset() const;

    // Whether it is still, before the first restart() or once it has died away.
    [[nodiscard]] bool finished() const;

private:
    settings m_settings;

    // Since restart(), no further than the duration.
    std::chrono::duration<float> m_elapsed { };
};
