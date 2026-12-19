#include "sprite_renderer.hpp"

#include "screen_quads.hpp"
#include "graphics/opengl/commands.hpp"

constexpr graphics::opengl::GLuint POSITION_LOCATION           = 0;
constexpr graphics::opengl::GLuint TEXTURE_COORDINATE_LOCATION = 1;
constexpr graphics::opengl::GLuint OPACITY_LOCATION            = 2;

SpriteRenderer::SpriteRenderer(const OpenGLFunctions& opengl, const settings& settings)
    : m_opengl(opengl)
    , m_sprite_buffer(ShaderBindings::SPRITE_BLOCK)
{
    m_vertex_array.create();

    m_vertex_array.attribute({ .location = POSITION_LOCATION, .components = 2, .type = graphics::opengl::vertex_array_attribute_type::float32, .offset = offsetof(sprite_vertex, position) });
    m_vertex_array.attribute({ .location = TEXTURE_COORDINATE_LOCATION, .components = 2, .type = graphics::opengl::vertex_array_attribute_type::float32, .offset = offsetof(sprite_vertex, texture_coordinate) });
    m_vertex_array.attribute({ .location = OPACITY_LOCATION, .components = 1, .type = graphics::opengl::vertex_array_attribute_type::float32, .offset = offsetof(sprite_vertex, opacity) });

    reserve(std::max(settings.sprite_capacity, std::size_t { 1 }));
}

SpriteRenderer::~SpriteRenderer()
{
    m_vertex_array.destroy();
    m_vertex_buffer.destroy();
    m_index_buffer.destroy();
}

void SpriteRenderer::set_viewport_size(const int width, const int height, const float display_scale)
{
    m_projection = ScreenQuads::projection(static_cast<float>(width) / display_scale, static_cast<float>(height) / display_scale);
}

void SpriteRenderer::add(const SpriteAtlas& atlas, const SpriteAtlas::sprite& sprite, const sprite_placement& placement)
{
    const sprite_draw one { .sprite = &sprite, .placement = placement };

    add(atlas, std::span { &one, 1 });
}

void SpriteRenderer::add(const SpriteAtlas& atlas, const std::span<const sprite_draw> sprites)
{
    for (const auto& [sprite, placement] : sprites)
    {
        const core::vec2 size { static_cast<float>(sprite->width) * placement.scale.x, static_cast<float>(sprite->height) * placement.scale.y };

        // The corners from the pivot before turning: top left, top right, bottom right, bottom left.
        const core::vec2 top_left { -placement.pivot.x * size.x, -placement.pivot.y * size.y };

        const std::array corners
        {
            top_left,
            top_left + core::vec2 { size.x, 0.0f },
            top_left + size,
            top_left + core::vec2 { 0.0f, size.y }
        };

        const std::array texture_coordinates
        {
            sprite->texture_minimum,
            core::vec2 { sprite->texture_maximum.x, sprite->texture_minimum.y },
            sprite->texture_maximum,
            core::vec2 { sprite->texture_minimum.x, sprite->texture_maximum.y }
        };

        // With y going down the screen, this turns clockwise.
        const float cosine = std::cos(placement.rotation);
        const float sine   = std::sin(placement.rotation);

        std::array<core::vec2, ScreenQuads::VERTICES_PER_QUAD> positions { };

        for (std::size_t corner = 0; corner < ScreenQuads::VERTICES_PER_QUAD; ++corner)
        {
            const core::vec2& offset = corners[corner];

            positions[corner] = placement.position + core::vec2 { offset.x * cosine - offset.y * sine, offset.x * sine + offset.y * cosine };
        }

        add_quad(atlas, positions, texture_coordinates, placement.opacity);
    }
}

void SpriteRenderer::add_sliced(const SpriteAtlas& atlas, const SpriteAtlas::sprite& sprite, const core::vec2& position, const core::vec2& size, const float border)
{
    // Corners can't reach past the sprite's middle. A border below 0, or that isn't a number, is 0: it would take
    // the edges from outside the sprite, from its neighbours in the atlas.
    const float checked_border = border > 0.0f ? border : 0.0f;
    const auto  sprite_border  = std::min({ checked_border, static_cast<float>(sprite.width) / 2.0f, static_cast<float>(sprite.height) / 2.0f });

    // The corners keep their size, unless two of them don't fit side by side.
    const auto border_across = std::min(sprite_border, size.x / 2.0f);
    const auto border_down   = std::min(sprite_border, size.y / 2.0f);

    // Where the three columns and rows start and end, on the screen and in the texture.
    const std::array screen_x { position.x, position.x + border_across, position.x + size.x - border_across, position.x + size.x };
    const std::array screen_y { position.y, position.y + border_down, position.y + size.y - border_down, position.y + size.y };

    const core::vec2 texel_size
    {
        (sprite.texture_maximum.x - sprite.texture_minimum.x) / static_cast<float>(sprite.width),
        (sprite.texture_maximum.y - sprite.texture_minimum.y) / static_cast<float>(sprite.height)
    };

    const std::array texture_x { sprite.texture_minimum.x, sprite.texture_minimum.x + sprite_border * texel_size.x, sprite.texture_maximum.x - sprite_border * texel_size.x, sprite.texture_maximum.x };
    const std::array texture_y { sprite.texture_minimum.y, sprite.texture_minimum.y + sprite_border * texel_size.y, sprite.texture_maximum.y - sprite_border * texel_size.y, sprite.texture_maximum.y };

    for (std::size_t row = 0; row < 3; ++row)
    {
        for (std::size_t column = 0; column < 3; ++column)
        {
            // Nothing would show of a piece with no width or height.
            if (screen_x[column + 1] <= screen_x[column] || screen_y[row + 1] <= screen_y[row])
            {
                continue;
            }

            add_quad(atlas,
                {
                    core::vec2 { screen_x[column], screen_y[row] },
                    core::vec2 { screen_x[column + 1], screen_y[row] },
                    core::vec2 { screen_x[column + 1], screen_y[row + 1] },
                    core::vec2 { screen_x[column], screen_y[row + 1] }
                },
                {
                    core::vec2 { texture_x[column], texture_y[row] },
                    core::vec2 { texture_x[column + 1], texture_y[row] },
                    core::vec2 { texture_x[column + 1], texture_y[row + 1] },
                    core::vec2 { texture_x[column], texture_y[row + 1] }
                },
                1.0f);
        }
    }
}

void SpriteRenderer::draw()
{
    if (!m_vertices.empty())
    {
        reserve(m_vertices.size() / ScreenQuads::VERTICES_PER_QUAD);

        // Sprites that didn't change since the last draw are already in the buffer.
        const bool same = m_vertices.size() == m_uploaded.size() && std::memcmp(m_vertices.data(), m_uploaded.data(), m_vertices.size() * sizeof(sprite_vertex)) == 0;

        if (!same)
        {
            m_vertex_buffer.update(std::as_bytes(std::span { m_vertices }), 0);
            m_uploaded = m_vertices;
        }

        m_sprite_buffer.set({ .projection = m_projection });
        m_vertex_array.bind();

        for (const atlas_run& run : m_runs)
        {
            run.atlas->bind(ShaderBindings::SPRITE_ATLAS_UNIT);

            graphics::opengl::Commands::draw_elements(graphics::opengl::command_primitive::triangles, static_cast<graphics::opengl::GLint>(run.first_sprite * ScreenQuads::INDICES_PER_QUAD), static_cast<graphics::opengl::GLsize>(run.sprites * ScreenQuads::INDICES_PER_QUAD));
        }
    }

    m_vertices.clear();
    m_runs.clear();
}

void SpriteRenderer::add_quad(const SpriteAtlas& atlas, const std::array<core::vec2, 4>& positions, const std::array<core::vec2, 4>& texture_coordinates, const float opacity)
{
    // A new run when the atlas changes.
    if (m_runs.empty() || m_runs.back().atlas != &atlas)
    {
        m_runs.push_back({ .atlas = &atlas, .first_sprite = m_vertices.size() / ScreenQuads::VERTICES_PER_QUAD });
    }

    ++m_runs.back().sprites;

    for (std::size_t corner = 0; corner < ScreenQuads::VERTICES_PER_QUAD; ++corner)
    {
        m_vertices.push_back({ .position = positions[corner], .texture_coordinate = texture_coordinates[corner], .opacity = opacity });
    }
}

void SpriteRenderer::reserve(const std::size_t sprites)
{
    if (sprites <= m_capacity)
    {
        return;
    }

    std::size_t capacity = std::max(m_capacity, std::size_t { 1 });

    while (capacity < sprites)
    {
        capacity *= 2;
    }

    // A buffer's storage can't grow, so the old buffers are deleted and bigger ones made. Deleting a buffer that
    // was never made does nothing.
    m_vertex_buffer.destroy();
    m_index_buffer.destroy();

    m_vertex_buffer.create();
    m_vertex_buffer.storage(std::vector<std::byte>(capacity * ScreenQuads::VERTICES_PER_QUAD * sizeof(sprite_vertex)), graphics::opengl::buffer_storage::dynamic);

    m_index_buffer.create();
    m_index_buffer.storage(std::as_bytes(std::span<const std::uint32_t> { ScreenQuads::indices(capacity) }), graphics::opengl::buffer_storage { });

    m_vertex_array.vertices_buffer(m_vertex_buffer, sizeof(sprite_vertex));
    m_vertex_array.elements_buffer(m_index_buffer);

    m_capacity = capacity;

    // The new buffer holds nothing yet.
    m_uploaded.clear();
}
