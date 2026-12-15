#pragma once

#include "sprite_atlas.hpp"
#include "sprite_renderer.hpp"
#include "core/vec2.hpp"

// The 2D side of ParticleSystem: many small sprites thrown out and left to fly flat on the screen, such as sparks,
// coins or leaves over the interface. Positions are in window pixels from the top left corner, so y grows downwards
// and gravity pulls pieces down the screen. Pieces fall, slow down in the air and turn, come to rest where they
// reach the floor, and fade out at the end of their life.
class SpriteParticleSystem
{
public:
    struct settings
    {
        // Where pieces start: anywhere in a box this size around the system's position. Zero starts them all at
        // one point, as for a burst.
        core::vec2 spread { 0.0f, 0.0f };

        // Each piece's starting velocity, picked between these on each axis, in pixels a second. Negative y goes
        // up the screen.
        core::vec2 velocity_minimum { 0.0f, 0.0f };
        core::vec2 velocity_maximum { 0.0f, 0.0f };

        // How fast pieces turn, in radians a second, clockwise, picked between these.
        float spin_minimum { };
        float spin_maximum { };

        // How much larger than in the atlas pieces are drawn, picked between these.
        float scale_minimum { 1.0f };
        float scale_maximum { 1.0f };

        // How fast pieces speed up down the screen, in pixels a second each second.
        float gravity { 980.0f };

        // How much of its speed a piece loses to the air each second, as in ParticleSystem.
        float drag { };

        // How many pieces start each second without emit(). 0 for none.
        float rate { };

        // How long a piece lasts from when it starts, and from when it lands, in seconds. It fades out over the
        // last fade_time of either, and is taken away at the end.
        float lifetime  { std::numeric_limits<float>::infinity() };
        float rest_time { std::numeric_limits<float>::infinity() };
        float fade_time { 0.5f };

        // How far down the window the floor is at a distance x across it, in pixels, which pieces land on. Without
        // one they fall until their lifetime ends.
        std::function<float(float x)> floor;
    };

    // The sprites are what the pieces look like, used in turn. They and their atlas must outlive the system. The
    // same seed flies the pieces the same way.
    SpriteParticleSystem(const SpriteAtlas& atlas, std::vector<const SpriteAtlas::sprite*> sprites, settings settings, std::uint32_t seed);

    // The centre of the box pieces start in, in window pixels.
    void set_position(const core::vec2& position);

    // Starts count pieces at once, such as a burst of sparks.
    void emit(int count);

    // Takes every piece away.
    void clear();

    // Moves, lands and ages the pieces, takes away the ones whose life is over, and starts new ones at the rate.
    void update(std::chrono::duration<float> elapsed);

    [[nodiscard]] std::size_t count() const;

    // Adds the pieces to the renderer, fading ones partly see-through, oldest first so newer ones cover them.
    // They show at the renderer's next draw().
    void draw(SpriteRenderer& renderer) const;

private:
    struct particle
    {
        const SpriteAtlas::sprite* sprite { };

        core::vec2 position;
        core::vec2 velocity;

        float angle { };
        float spin  { };
        float scale { };

        // Seconds since it started, and since it landed.
        float age      { };
        float rest_age { };

        bool resting { };
    };

    void start(int count);

    // How much the piece shows, from 1 until it starts fading out down to 0 at the end of its life.
    [[nodiscard]] float visibility(const particle& particle) const;

    [[nodiscard]] float between(float minimum, float maximum);

    const SpriteAtlas&                      m_atlas;
    std::vector<const SpriteAtlas::sprite*> m_sprites;
    settings                                m_settings;
    std::mt19937                            m_random;

    core::vec2 m_position { 0.0f, 0.0f };

    std::vector<particle> m_particles;

    // Which of the sprites the next piece uses.
    std::size_t m_next_sprite { };

    // The part of a piece the rate has made due but not yet started, so slow rates still start pieces.
    float m_due { };
};
