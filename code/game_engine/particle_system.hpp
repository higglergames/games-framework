#pragma once

#include "camera.hpp"
#include "model.hpp"
#include "particle_flight.hpp"
#include "renderer.hpp"
#include "mathematics/vec3.hpp"

// Many small pieces thrown out and left to fly, such as confetti, snow, dust, sparks or debris. Each piece is one
// object of a model, turning around the centre of its box. Pieces fall with gravity, slow down in the air and
// tumble, come to rest where they reach the floor, lying the way the model has them, and fade out at the end of
// their life.
class ParticleSystem
{
    // What a piece shows, and the axis it tumbles around until it lands.
    struct look
    {
        const Model::object* object { };

        math::vec3 axis { };
    };

    using Flight = ParticleFlight<math::vec3, look>;

public:
    struct settings
    {
        // How pieces start, fly and fade, in units and seconds, as ParticleFlight has them.
        Flight::settings flight;

        // How fast pieces speed up downwards, in units a second each second.
        float gravity { 9.8f };

        // The height of the floor at a point (x, z), which pieces land on. Without one they fall until their
        // lifetime ends.
        std::function<float(float x, float z)> floor;
    };

    // The model's objects are what the pieces look like, used in turn, so the model must outlive the system. The
    // same seed flies the pieces the same way.
    ParticleSystem(const Model& model, settings settings, std::uint32_t seed);

    // The centre of the box pieces start in.
    void set_position(const math::vec3& position);

    // Starts count pieces at once, such as a burst of confetti, taking the oldest away past maximum_count. None
    // for a count of 0 or less.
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
    // The pieces of each of the model's objects are drawn instanced, one call per part, so the bound shader
    // program must read instances, as blinn_phong_instanced.vert does.
    void draw_solid(Renderer& renderer);

    // Draws the parts of pieces that are see-through or fading out, farthest piece first, with the same kind of
    // program. Pieces next to each other in that order that look the same are drawn in one call. Draw them after
    // everything solid, with a pipeline that blends and doesn't write depth, as Renderer::draw_see_through.
    void draw_see_through(Renderer& renderer, const Camera& camera);

private:
    using particle = Flight::particle;

    // The next piece's look: the model's next object, in turn, and a random axis.
    [[nodiscard]] look next_look();

    // Brings the piece to rest, laid flat, if it is falling and has reached the floor.
    void land(particle& particle) const;

    // A piece to draw see-through, with how much it shows and how far it is from the camera, squared.
    struct see_through_piece
    {
        const particle* piece { };

        float shown    { };
        float distance { };
    };

    // Where and how the piece is drawn.
    [[nodiscard]] static Renderer::instance instance_of(const particle& particle, float shown);

    // Draws the parts of the object that are see-through, or all of them when fading, for the instances.
    void draw_see_through_run(Renderer& renderer, const Model::object& object, bool fading) const;

    // A random direction, length 1.
    [[nodiscard]] math::vec3 random_axis();

    const Model& m_model;
    Flight       m_flight;

    float                                  m_gravity { };
    std::function<float(float x, float z)> m_floor;

    // Which of the model's objects the next piece uses.
    std::size_t m_next_object { };

    // Kept between frames, so drawing doesn't allocate them each time.
    std::vector<see_through_piece>  m_see_through;
    std::vector<Renderer::instance> m_instances;
};
