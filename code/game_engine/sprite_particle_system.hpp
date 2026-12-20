#pragma once

#include "particle_flight.hpp"
#include "sprite_atlas.hpp"
#include "sprite_renderer.hpp"

// The 2D side of ParticleSystem: many small sprites thrown out and left to fly flat on the screen, such as sparks,
// coins or leaves over the interface. Positions are in window pixels from the top left corner, so y grows downwards
// and gravity pulls pieces down the screen. Pieces fall, slow down in the air and turn, come to rest where they
// reach the floor, and fade out at the end of their life.
class SpriteParticleSystem
{
    // What a piece shows, and how much larger than in the atlas.
    struct look
    {
        const SpriteAtlas::sprite* sprite { };

        float scale { };
    };

    using Flight = ParticleFlight<core::vec2, look>;

public:
    struct settings
    {
        // How pieces start, fly and fade, in window pixels and seconds, as ParticleFlight has them. Negative y
        // goes up the screen, and spin turns pieces clockwise.
        Flight::settings flight;

        // How much larger than in the atlas pieces are drawn, picked between these.
        float scale_minimum { 1.0f };
        float scale_maximum { 1.0f };

        // How fast pieces speed up down the screen, in pixels a second each second.
        float gravity { 980.0f };

        // How far down the window the floor is at a distance x across it, in pixels, which pieces land on. Without
        // one they fall until their lifetime ends.
        std::function<float(float x)> floor;
    };

    // The sprites are what the pieces look like, used in turn. They and their atlas must outlive the system. The
    // same seed flies the pieces the same way.
    SpriteParticleSystem(const SpriteAtlas& atlas, std::vector<const SpriteAtlas::sprite*> sprites, settings settings, std::uint32_t seed);

    // The centre of the box pieces start in, in window pixels.
    void set_position(const core::vec2& position);

    // Starts count pieces at once, such as a burst of sparks, taking the oldest away past maximum_count. None
    // for a count of 0 or less.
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
    using particle = Flight::particle;

    // The next piece's look: the next sprite, in turn, at a random scale.
    [[nodiscard]] look next_look();

    // Brings the piece to rest, at the angle it came down, if it is falling and has reached the floor.
    void land(particle& particle) const;

    const SpriteAtlas&                      m_atlas;
    std::vector<const SpriteAtlas::sprite*> m_sprites;
    Flight                                  m_flight;

    float                         m_scale_minimum { };
    float                         m_scale_maximum { };
    float                         m_gravity       { };
    std::function<float(float x)> m_floor;

    // Which of the sprites the next piece uses.
    std::size_t m_next_sprite { };
};
