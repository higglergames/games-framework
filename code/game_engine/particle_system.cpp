#include "particle_system.hpp"

// Pieces rest a hair above the floor, so their bottom doesn't flicker into it.
constexpr float REST_LIFT = 0.001f;

ParticleSystem::ParticleSystem(const Model& model, settings settings, const std::uint32_t seed)
    : m_model(model)
    , m_flight(std::move(settings.flight), seed)
    , m_gravity(settings.gravity)
    , m_floor(std::move(settings.floor))
{
    if (m_model.objects().empty())
    {
        throw std::invalid_argument("A particle system needs a model with at least one object");
    }
}

void ParticleSystem::set_position(const core::vec3& position)
{
    m_flight.set_position(position);
}

void ParticleSystem::emit(const int count)
{
    m_flight.emit(count, [this] { return next_look(); });
}

void ParticleSystem::clear()
{
    m_flight.clear();
}

void ParticleSystem::update(const std::chrono::duration<float> elapsed)
{
    m_flight.update(elapsed.count(), core::vec3 { 0.0f, -m_gravity, 0.0f }, [this] { return next_look(); }, [this](particle& particle) { land(particle); });
}

ParticleSystem::look ParticleSystem::next_look()
{
    const std::deque<Model::object>& objects = m_model.objects();
    const Model::object&             object  = objects[m_next_object];

    m_next_object = (m_next_object + 1) % objects.size();

    return { .object = &object, .axis = random_axis() };
}

void ParticleSystem::land(particle& particle) const
{
    if (!m_floor || particle.velocity.y >= 0.0f)
    {
        return;
    }

    // Laid flat, the centre of its box is half the box's height above its bottom.
    const float rest_height = m_floor(particle.position.x, particle.position.z) + particle.look.object->bounds.size().y * 0.5f + REST_LIFT;

    if (particle.position.y <= rest_height)
    {
        particle.position.y = rest_height;
        particle.velocity   = { 0.0f, 0.0f, 0.0f };
        particle.angle      = 0.0f;
        particle.resting    = true;
    }
}

void ParticleSystem::warm_up(const std::chrono::duration<float> time)
{
    constexpr std::chrono::duration<float> STEP { 1.0f / 60.0f };

    for (std::chrono::duration<float> done { 0.0f }; done < time; done += STEP)
    {
        update(STEP);
    }
}

std::size_t ParticleSystem::count() const
{
    return m_flight.count();
}

void ParticleSystem::draw_solid(Renderer& renderer)
{
    for (const Model::object& object : m_model.objects())
    {
        // A piece fading out is drawn see-through instead.
        m_instances.clear();

        for (const particle& particle : m_flight.particles())
        {
            if (particle.look.object == &object && m_flight.visibility(particle) >= 1.0f)
            {
                m_instances.push_back(instance_of(particle, 1.0f));
            }
        }

        for (const Model::part& part : object.parts)
        {
            if (!part.surface.is_see_through())
            {
                renderer.draw_instanced(part.mesh, part.surface, m_instances);
            }
        }
    }
}

void ParticleSystem::draw_see_through(Renderer& renderer, const Camera& camera)
{
    m_see_through.clear();

    for (const particle& particle : m_flight.particles())
    {
        const float shown = m_flight.visibility(particle);

        if (shown < 1.0f || std::ranges::any_of(particle.look.object->parts, [](const Model::part& part) { return part.surface.is_see_through(); }))
        {
            const core::vec3 offset = particle.position - camera.position();

            m_see_through.push_back({ .piece = &particle, .shown = shown, .distance = dot(offset, offset) });
        }
    }

    std::ranges::sort(m_see_through, std::ranges::greater { }, &see_through_piece::distance);

    // Pieces of the same object next to each other in the order, all fading or none, are drawn in one call per
    // part. Within one, each part is drawn for every piece before the next part.
    for (std::size_t start = 0; start < m_see_through.size();)
    {
        const Model::object& object = *m_see_through[start].piece->look.object;
        const bool           fading = m_see_through[start].shown < 1.0f;

        m_instances.clear();

        std::size_t end = start;

        for (; end < m_see_through.size(); ++end)
        {
            const see_through_piece& next = m_see_through[end];

            if (next.piece->look.object != &object || (next.shown < 1.0f) != fading)
            {
                break;
            }

            m_instances.push_back(instance_of(*next.piece, next.shown));
        }

        draw_see_through_run(renderer, object, fading);

        start = end;
    }
}

Renderer::instance ParticleSystem::instance_of(const particle& particle, const float shown)
{
    // Turns around the centre of its box, which the model can put anywhere.
    const math::mat4 placement = math::mat4::translation(particle.position) * math::mat4::rotation(particle.look.axis, particle.angle) * math::mat4::translation(core::vec3 { 0.0f, 0.0f, 0.0f } - particle.look.object->bounds.centre());

    return { .model = placement, .normal_matrix = placement.normal_matrix(), .opacity = shown };
}

void ParticleSystem::draw_see_through_run(Renderer& renderer, const Model::object& object, const bool fading) const
{
    for (const Model::part& part : object.parts)
    {
        if (fading || part.surface.is_see_through())
        {
            renderer.draw_instanced(part.mesh, part.surface, m_instances);
        }
    }
}

// TODO maybe a function in the random class? seems reusable
core::vec3 ParticleSystem::random_axis()
{
    // A random point in the cube, kept only inside the ball so every direction is as likely.
    while (true)
    {
        const core::vec3 point
        {
            .x = m_flight.between(-1.0f, 1.0f),
            .y = m_flight.between(-1.0f, 1.0f),
            .z = m_flight.between(-1.0f, 1.0f)
        };

        if (const auto length = point.length(); length > 0.01f && length <= 1.0f)
        {
            return point * (1.0f / length);
        }
    }
}
