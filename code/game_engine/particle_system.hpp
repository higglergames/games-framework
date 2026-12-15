#pragma once

#include "camera.hpp"
#include "model.hpp"
#include "renderer.hpp"
#include "mathematics/vec3.hpp"

// Many small pieces thrown out and left to fly, such as confetti, snow, dust, sparks or debris. Each piece is one
// object of a model, turning around the centre of its box. Pieces fall with gravity, slow down in the air and
// tumble, come to rest where they reach the floor, lying the way the model has them, and fade out at the end of
// their life.
class ParticleSystem
{
public:
    struct settings
    {
        // Where pieces start: anywhere in a box this size around the system's position. Zero starts them all at
        // one point, as for a burst.
        math::vec3 spread { 0.0f, 0.0f, 0.0f };

        // Each piece's starting velocity, picked between these on each axis, in units a second.
        math::vec3 velocity_minimum { 0.0f, 0.0f, 0.0f };
        math::vec3 velocity_maximum { 0.0f, 0.0f, 0.0f };

        // How fast pieces tumble around an axis of their own, in radians a second, picked between these.
        float spin_minimum { };
        float spin_maximum { };

        // How fast pieces speed up downwards, in units a second each second.
        float gravity { 9.8f };

        // How much of its speed a piece loses to the air each second: 0 for none, more for light pieces that
        // flutter down. A piece falls no faster than gravity / drag.
        float drag { };

        // How many pieces start each second without emit(), as for falling snow. 0 for none.
        float rate { };

        // How long a piece lasts from when it starts, and from when it lands, in seconds. It fades out over the
        // last fade_time of either, and is taken away at the end.
        float lifetime  { std::numeric_limits<float>::infinity() };
        float rest_time { std::numeric_limits<float>::infinity() };
        float fade_time { 0.5f };

        // The height of the floor at a point (x, z), which pieces land on. Without one they fall until their
        // lifetime ends.
        std::function<float(float x, float z)> floor;
    };

    // The model's objects are what the pieces look like, used in turn, so the model must outlive the system. The
    // same seed flies the pieces the same way.
    ParticleSystem(const Model& model, settings settings, std::uint32_t seed);

    // The centre of the box pieces start in.
    void set_position(const math::vec3& position);

    // Starts count pieces at once, such as a burst of confetti.
    void emit(int count);

    // Takes every piece away.
    void clear();

    // Moves, lands and ages the pieces, takes away the ones whose life is over, and starts new ones at the rate.
    void update(std::chrono::duration<float> elapsed);

    // Updates for a while in steps of a frame at 60 frames a second, so pieces that start at a rate, such as
    // snow, are already everywhere when they first show.
    void warm_up(std::chrono::duration<float> time);

    [[nodiscard]] std::size_t count() const;

    // Draws the parts of pieces that are solid: in the shadow map, and in the window before anything see-through.
    void draw_solid(const Renderer& renderer) const;

    // Draws the parts of pieces that are see-through or fading out, farthest piece first. Draw them after
    // everything solid, with a pipeline that blends and doesn't write depth, as Renderer::draw_see_through.
    void draw_see_through(const Renderer& renderer, const Camera& camera) const;

private:
    struct particle
    {
        const Model::object* object { };

        math::vec3 position;
        math::vec3 velocity;

        // It tumbles around the axis, at spin radians a second, until it lands.
        math::vec3 axis;
        float      angle { };
        float      spin  { };

        // Seconds since it started, and since it landed.
        float age      { };
        float rest_age { };

        bool resting { };
    };

    void start(int count);

    // How much the piece shows, from 1 until it starts fading out down to 0 at the end of its life.
    [[nodiscard]] float visibility(const particle& particle) const;

    // Draws the parts of the piece that are see-through once it fades, or the ones that are solid.
    void draw(const Renderer& renderer, const particle& particle, bool see_through) const;

    [[nodiscard]] float between(float minimum, float maximum);

    // A random direction, length 1.
    [[nodiscard]] math::vec3 random_axis();

    const Model& m_model;
    settings     m_settings;
    std::mt19937 m_random;

    math::vec3 m_position { 0.0f, 0.0f, 0.0f };

    std::vector<particle> m_particles;

    // Which of the model's objects the next piece uses.
    std::size_t m_next_object { };

    // The part of a piece the rate has made due but not yet started, so slow rates still start pieces.
    float m_due { };
};
