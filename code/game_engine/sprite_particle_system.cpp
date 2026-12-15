#include "sprite_particle_system.hpp"

SpriteParticleSystem::SpriteParticleSystem(const SpriteAtlas& atlas, std::vector<const SpriteAtlas::sprite*> sprites, settings settings, const std::uint32_t seed)
    : m_atlas(atlas)
    , m_sprites(std::move(sprites))
    , m_settings(std::move(settings))
    , m_random(seed)
{
    if (m_sprites.empty() || std::ranges::contains(m_sprites, nullptr))
    {
        throw std::invalid_argument("A sprite particle system needs at least one sprite, and no missing ones");
    }
}

void SpriteParticleSystem::set_position(const core::vec2& position)
{
    m_position = position;
}

void SpriteParticleSystem::emit(const int count)
{
    start(count);
}

void SpriteParticleSystem::clear()
{
    m_particles.clear();
    m_due = 0.0f;
}

void SpriteParticleSystem::update(const std::chrono::duration<float> elapsed)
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
        particle.velocity.y += m_settings.gravity * seconds;
        particle.position    = particle.position + particle.velocity * seconds;
        particle.angle      += particle.spin * seconds;

        if (!m_settings.floor || particle.velocity.y <= 0.0f)
        {
            continue;
        }

        // Its centre rests half its height above the floor.
        const float rest_y = m_settings.floor(particle.position.x) - static_cast<float>(particle.sprite->height) * particle.scale * 0.5f;

        if (particle.position.y >= rest_y)
        {
            particle.position.y = rest_y;
            particle.velocity   = { 0.0f, 0.0f };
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

std::size_t SpriteParticleSystem::count() const
{
    return m_particles.size();
}

void SpriteParticleSystem::draw(SpriteRenderer& renderer) const
{
    for (const particle& particle : m_particles)
    {
        renderer.add(m_atlas, *particle.sprite,
        {
            .position = particle.position,
            .scale    = { particle.scale, particle.scale },
            .rotation = particle.angle,
            .opacity  = visibility(particle)
        });
    }
}

void SpriteParticleSystem::start(const int count)
{
    for (int index = 0; index < count; ++index)
    {
        const SpriteAtlas::sprite* sprite = m_sprites[m_next_sprite];

        m_next_sprite = (m_next_sprite + 1) % m_sprites.size();

        const core::vec2 offset { between(-0.5f, 0.5f) * m_settings.spread.x, between(-0.5f, 0.5f) * m_settings.spread.y };

        m_particles.push_back(
        {
            .sprite   = sprite,
            .position = m_position + offset,
            .velocity =
            {
                between(m_settings.velocity_minimum.x, m_settings.velocity_maximum.x),
                between(m_settings.velocity_minimum.y, m_settings.velocity_maximum.y)
            },
            .angle    = between(0.0f, 2.0f * std::numbers::pi_v<float>),
            .spin     = between(m_settings.spin_minimum, m_settings.spin_maximum),
            .scale    = between(m_settings.scale_minimum, m_settings.scale_maximum)
        });
    }
}

float SpriteParticleSystem::visibility(const particle& particle) const
{
    if (m_settings.fade_time <= 0.0f)
    {
        return 1.0f;
    }

    // Whichever ends first, its life or its rest. An endless one never fades.
    const float left = std::min(m_settings.lifetime - particle.age, m_settings.rest_time - particle.rest_age);

    return std::clamp(left / m_settings.fade_time, 0.0f, 1.0f);
}

float SpriteParticleSystem::between(const float minimum, const float maximum)
{
    return minimum + (maximum - minimum) * std::uniform_real_distribution<float> { 0.0f, 1.0f }(m_random);
}
