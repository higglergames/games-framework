#include "shadow_map.hpp"

#include "graphics/opengl/commands.hpp"

ShadowMap::ShadowMap(const OpenGLFunctions& opengl, const settings& settings)
    : m_framebuffer(opengl)
    , m_sampler(opengl, { .filter = graphics::opengl::texture_sampler_filter::linear, .wrap = graphics::opengl::texture_sampler_wrap::clamp_to_edge, .compare_depth = true })
{
    m_depth.create();
    m_depth.allocate({ .width = settings.size, .height = settings.size, .format = graphics::opengl::texture_format::depth32f });

    m_framebuffer.attach_depth(m_depth);
    m_framebuffer.check_complete();
}

ShadowMap::~ShadowMap()
{
    m_depth.destroy();
}

void ShadowMap::fit(const directional_light& light, const math::aabb& bounds)
{
    // A sphere around the box covers it from any direction, so the light can turn without the box poking out.
    const math::vec3 centre = bounds.centre();
    const float      radius = std::max(bounds.size().length() * 0.5f, 0.001f);

    const math::vec3 direction = light.direction.normalized();

    // look_at needs an up direction that isn't along the view, which y is for a light straight down.
    const math::vec3 up = std::abs(direction.y) > 0.99f ? math::vec3 { 0.0f, 0.0f, 1.0f } : math::vec3 { 0.0f, 1.0f, 0.0f };

    // The light sits on the sphere, looking through it to the far side.
    const math::vec3 eye = centre - direction * radius;

    const math::mat4 view       = math::mat4::look_at(eye, centre, up);
    const math::mat4 projection = math::mat4::orthographic(-radius, radius, -radius, radius, 0.0f, 2.0f * radius);

    m_view_projection = projection * view;
    m_texel_size      = 2.0f * radius / static_cast<float>(m_depth.width());

    // Depths go from 0 to 1 across the 2 * radius the light sees, so one texel's width is this much depth.
    m_depth_bias = m_texel_size / (2.0f * radius);
}

void ShadowMap::begin()
{
    m_framebuffer.bind();

    graphics::opengl::Commands::clear(graphics::opengl::command_clear_buffer::depth);
}

void ShadowMap::bind(const graphics::opengl::GLuint unit) const
{
      m_depth.bind(unit);
    m_sampler.bind(unit);
}

const math::mat4& ShadowMap::view_projection() const
{
    return m_view_projection;
}

float ShadowMap::texel_size() const
{
    return m_texel_size;
}

float ShadowMap::depth_bias() const
{
    return m_depth_bias;
}
