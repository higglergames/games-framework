#include "sprite_particle_system.hpp"

#include "math/functions.hpp"

SpriteParticleSystem::SpriteParticleSystem(const SpriteAtlas& atlas, std::vector<const SpriteAtlas::sprite*> sprites, settings settings, const std::uint32_t seed)
    : m_atlas(atlas)
    , m_sprites(std::move(sprites))
    , m_flight(std::move(settings.flight), seed)
    , m_scale_minimum(settings.scale_minimum)
    , m_scale_maximum(settings.scale_maximum)
    , m_gravity(settings.gravity)
    , m_floor(std::move(settings.floor))
{
    if (m_sprites.empty() || std::ranges::contains(m_sprites, nullptr))
    {
        throw std::invalid_argument("A sprite particle system needs at least one sprite, and no missing ones");
    }
}

void SpriteParticleSystem::set_position(const core::vec2& position)
{
    m_flight.set_position(position);
}

void SpriteParticleSystem::emit(const int count)
{
    m_flight.emit(count, [this] { return next_look(); });
}

void SpriteParticleSystem::clear()
{
    m_flight.clear();
}

void SpriteParticleSystem::update(const std::chrono::duration<float> elapsed)
{
    m_flight.update(elapsed.count(), core::vec2 { 0.0f, m_gravity }, [this] { return next_look(); }, [this](particle& particle) { land(particle); });
}

std::size_t SpriteParticleSystem::count() const
{
    return m_flight.count();
}

void SpriteParticleSystem::draw(SpriteRenderer& renderer) const
{
    for (const particle& particle : m_flight.particles())
    {
        renderer.add(m_atlas, *particle.look.sprite,
        {
            .position = particle.position,
            .scale    = { particle.look.scale, particle.look.scale },
            .rotation = particle.angle,
            .opacity  = m_flight.visibility(particle)
        });
    }
}

SpriteParticleSystem::look SpriteParticleSystem::next_look()
{
    const SpriteAtlas::sprite* sprite = m_sprites[m_next_sprite];

    m_next_sprite = (m_next_sprite + 1) % m_sprites.size();

    return { .sprite = sprite, .scale = m_flight.between(m_scale_minimum, m_scale_maximum) };
}

void SpriteParticleSystem::land(particle& particle) const
{
    if (!m_floor || particle.velocity.y <= 0.0f)
    {
        return;
    }

    // Its centre rests half the height of its turned box above the floor, so it lands on its lowest corner or
    // edge at whatever angle it comes down, and keeps that angle.
    const float width       = static_cast<float>(particle.look.sprite->width) * particle.look.scale;
    const float height      = static_cast<float>(particle.look.sprite->height) * particle.look.scale;
    const float half_height = (std::abs(width * math::sin(particle.angle)) + std::abs(height * math::cos(particle.angle))) * 0.5f;
    const float rest_y      = m_floor(particle.position.x) - half_height;

    if (particle.position.y >= rest_y)
    {
        particle.position.y = rest_y;
        particle.velocity   = { 0.0f, 0.0f };
        particle.resting    = true;
    }
}
