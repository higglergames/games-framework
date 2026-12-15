#include "particle_system.hpp"

// Pieces rest a hair above the floor, so their bottom doesn't flicker into it.
constexpr float REST_LIFT = 0.001f;

ParticleSystem::ParticleSystem(const Model& model, settings settings, const std::uint32_t seed)
    : m_model(model)
    , m_settings(std::move(settings))
    , m_random(seed)
{
    if (m_model.objects().empty())
    {
        throw std::invalid_argument("A particle system needs a model with at least one object");
    }
}

void ParticleSystem::set_position(const math::vec3& position)
{
    m_position = position;
}

void ParticleSystem::emit(const int count)
{
    start(count);
}

void ParticleSystem::clear()
{
    m_particles.clear();
    m_due = 0.0f;
}

void ParticleSystem::update(const std::chrono::duration<float> elapsed)
{
    const float seconds = elapsed.count();
    const float kept    = std::max(0.0f, 1.0f - m_settings.drag * seconds);

    for (particle& particle : m_particles)
    {
        particle.age += seconds;

        if (particle.resting)
        {
            particle.rest_age += seconds;

            continue;
        }

        particle.velocity    = particle.velocity * kept;
        particle.velocity.y -= m_settings.gravity * seconds;
        particle.position    = particle.position + particle.velocity * seconds;
        particle.angle      += particle.spin * seconds;

        if (!m_settings.floor || particle.velocity.y >= 0.0f)
        {
            continue;
        }

        // Laid flat, the centre of its box is half the box's height above its bottom.
        const float rest_height = m_settings.floor(particle.position.x, particle.position.z) + particle.object->bounds.size().y * 0.5f + REST_LIFT;

        if (particle.position.y <= rest_height)
        {
            particle.position.y = rest_height;
            particle.velocity   = { 0.0f, 0.0f, 0.0f };
            particle.angle      = 0.0f;
            particle.resting    = true;
        }
    }

    std::erase_if(m_particles, [this](const particle& particle)
    {
        return particle.age >= m_settings.lifetime || particle.rest_age >= m_settings.rest_time;
    });

    m_due += m_settings.rate * seconds;

    const float due = std::floor(m_due);

    m_due -= due;

    start(static_cast<int>(due));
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
    return m_particles.size();
}

void ParticleSystem::draw_solid(const Renderer& renderer) const
{
    for (const particle& particle : m_particles)
    {
        draw(renderer, particle, false);
    }
}

void ParticleSystem::draw_see_through(const Renderer& renderer, const Camera& camera) const
{
    std::vector<const particle*> see_through;

    for (const particle& particle : m_particles)
    {
        const bool fading = visibility(particle) < 1.0f;

        if (fading || std::ranges::any_of(particle.object->parts, [](const Model::part& part) { return part.surface.is_see_through(); }))
        {
            see_through.push_back(&particle);
        }
    }

    const auto distance = [&camera](const particle* particle)
    {
        const math::vec3 offset = particle->position - camera.position();

        return math::vec3::dot(offset, offset);
    };

    std::ranges::sort(see_through, std::ranges::greater { }, distance);

    for (const particle* particle : see_through)
    {
        draw(renderer, *particle, true);
    }
}

void ParticleSystem::start(const int count)
{
    const std::deque<Model::object>& objects = m_model.objects();

    for (int index = 0; index < count; ++index)
    {
        const Model::object& object = objects[m_next_object];

        m_next_object = (m_next_object + 1) % objects.size();

        const math::vec3 offset
        {
            between(-0.5f, 0.5f) * m_settings.spread.x,
            between(-0.5f, 0.5f) * m_settings.spread.y,
            between(-0.5f, 0.5f) * m_settings.spread.z
        };

        m_particles.push_back(
        {
            .object   = &object,
            .position = m_position + offset,
            .velocity =
            {
                between(m_settings.velocity_minimum.x, m_settings.velocity_maximum.x),
                between(m_settings.velocity_minimum.y, m_settings.velocity_maximum.y),
                between(m_settings.velocity_minimum.z, m_settings.velocity_maximum.z)
            },
            .axis     = random_axis(),
            .angle    = between(0.0f, 2.0f * std::numbers::pi_v<float>),
            .spin     = between(m_settings.spin_minimum, m_settings.spin_maximum)
        });
    }
}

float ParticleSystem::visibility(const particle& particle) const
{
    if (m_settings.fade_time <= 0.0f)
    {
        return 1.0f;
    }

    // Whichever ends first, its life or its rest. An endless one never fades.
    const float left = std::min(m_settings.lifetime - particle.age, m_settings.rest_time - particle.rest_age);

    return std::clamp(left / m_settings.fade_time, 0.0f, 1.0f);
}

void ParticleSystem::draw(const Renderer& renderer, const particle& particle, const bool see_through) const
{
    const float shown = visibility(particle);

    // Turns around the centre of its box, which the model can put anywhere.
    const math::mat4 placement = math::mat4::translation(particle.position) * math::mat4::rotation(particle.axis, particle.angle) * math::mat4::translation(math::vec3 { 0.0f, 0.0f, 0.0f } - particle.object->bounds.centre());

    for (const Model::part& part : particle.object->parts)
    {
        material surface = part.surface;

        surface.opacity *= shown;

        if (surface.is_see_through() == see_through)
        {
            renderer.draw(part.mesh, surface, placement);
        }
    }
}

float ParticleSystem::between(const float minimum, const float maximum)
{
    return minimum + (maximum - minimum) * std::uniform_real_distribution<float> { 0.0f, 1.0f }(m_random);
}

math::vec3 ParticleSystem::random_axis()
{
    // A random point in the cube, kept only inside the ball so every direction is as likely.
    while (true)
    {
        const math::vec3 point { between(-1.0f, 1.0f), between(-1.0f, 1.0f), between(-1.0f, 1.0f) };
        const float      length = point.length();

        if (length > 0.01f && length <= 1.0f)
        {
            return point * (1.0f / length);
        }
    }
}
