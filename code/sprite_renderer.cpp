#include "sprite_renderer.hpp"

#include "commands.hpp"

constexpr GLuint POSITION_LOCATION           = 0;
constexpr GLuint TEXTURE_COORDINATE_LOCATION = 1;

// The binding points in the sprite shaders' layout(binding = ...). The shadow map has unit 0 and the font atlas
// unit 1.
constexpr GLuint SPRITE_BINDING = 5;
constexpr GLuint ATLAS_UNIT     = 2;

// Corners of a sprite's quad.
constexpr std::size_t VERTICES_PER_QUAD = 4;
constexpr std::size_t INDICES_PER_QUAD  = 6;

SpriteRenderer::SpriteRenderer(const OpenGLFunctions& opengl, const settings& settings)
    : m_settings(settings)
    , m_vertex_buffer(opengl, std::vector<std::byte>(settings.sprites_per_draw * VERTICES_PER_QUAD * sizeof(sprite_vertex)), BufferStorage::Dynamic)
    , m_index_buffer(opengl, std::as_bytes(std::span<const std::uint32_t> { quad_indices(settings.sprites_per_draw) }))
    , m_vertex_array(opengl)
    , m_sprite_buffer(opengl, SPRITE_BINDING)
{
    m_vertex_array.set_vertex_buffer(m_vertex_buffer, sizeof(sprite_vertex));
    m_vertex_array.set_index_buffer(m_index_buffer);

    m_vertex_array.add_float_attribute(POSITION_LOCATION, 2, offsetof(sprite_vertex, position));
    m_vertex_array.add_float_attribute(TEXTURE_COORDINATE_LOCATION, 2, offsetof(sprite_vertex, texture_coordinate));
}

void SpriteRenderer::set_viewport_size(const int width, const int height)
{
    // Pixels from the top left corner: y = 0 is the top edge and y = height the bottom one.
    m_projection = math::mat4::orthographic(0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f, -1.0f, 1.0f);
}

void SpriteRenderer::draw(const SpriteAtlas& atlas, const SpriteAtlas::sprite& sprite, const sprite_placement& placement) const
{
    const sprite_draw one { .sprite = &sprite, .placement = placement };

    draw(atlas, std::span { &one, 1 });
}

void SpriteRenderer::draw(const SpriteAtlas& atlas, const std::span<const sprite_draw> sprites) const
{
    std::vector<sprite_vertex> vertices;

    vertices.reserve(sprites.size() * VERTICES_PER_QUAD);

    for (const auto& [sprite, placement] : sprites)
    {
        const math::vec2 size { static_cast<float>(sprite->width) * placement.scale.x, static_cast<float>(sprite->height) * placement.scale.y };

        // The corners from the pivot before turning: top left, top right, bottom right, bottom left.
        const math::vec2 top_left { -placement.pivot.x * size.x, -placement.pivot.y * size.y };

        const std::array<math::vec2, VERTICES_PER_QUAD> corners
        {
            top_left,
            top_left + math::vec2 { size.x, 0.0f },
            top_left + size,
            top_left + math::vec2 { 0.0f, size.y }
        };

        const std::array<math::vec2, VERTICES_PER_QUAD> texture_coordinates
        {
            sprite->texture_minimum,
            math::vec2 { sprite->texture_maximum.x, sprite->texture_minimum.y },
            sprite->texture_maximum,
            math::vec2 { sprite->texture_minimum.x, sprite->texture_maximum.y }
        };

        // With y going down the screen, this turns clockwise.
        const float cosine = std::cos(placement.rotation);
        const float sine   = std::sin(placement.rotation);

        std::array<math::vec2, VERTICES_PER_QUAD> positions;

        for (std::size_t corner = 0; corner < VERTICES_PER_QUAD; ++corner)
        {
            const math::vec2& offset = corners[corner];

            positions[corner] = placement.position + math::vec2 { offset.x * cosine - offset.y * sine, offset.x * sine + offset.y * cosine };
        }

        add_quad(vertices, positions, texture_coordinates);
    }

    draw_quads(atlas, vertices);
}

void SpriteRenderer::draw_sliced(const SpriteAtlas& atlas, const SpriteAtlas::sprite& sprite, const math::vec2& position, const math::vec2& size, const float border) const
{
    // Corners can't reach past the sprite's middle.
    const float sprite_border = std::min({ border, static_cast<float>(sprite.width) / 2.0f, static_cast<float>(sprite.height) / 2.0f });

    // The corners keep their size, unless two of them don't fit side by side.
    const float border_across = std::min(sprite_border, size.x / 2.0f);
    const float border_down   = std::min(sprite_border, size.y / 2.0f);

    // Where the three columns and rows start and end, on the screen and in the texture.
    const std::array<float, 4> screen_x { position.x, position.x + border_across, position.x + size.x - border_across, position.x + size.x };
    const std::array<float, 4> screen_y { position.y, position.y + border_down, position.y + size.y - border_down, position.y + size.y };

    const math::vec2 texel_size
    {
        (sprite.texture_maximum.x - sprite.texture_minimum.x) / static_cast<float>(sprite.width),
        (sprite.texture_maximum.y - sprite.texture_minimum.y) / static_cast<float>(sprite.height)
    };

    const std::array<float, 4> texture_x { sprite.texture_minimum.x, sprite.texture_minimum.x + sprite_border * texel_size.x, sprite.texture_maximum.x - sprite_border * texel_size.x, sprite.texture_maximum.x };
    const std::array<float, 4> texture_y { sprite.texture_minimum.y, sprite.texture_minimum.y + sprite_border * texel_size.y, sprite.texture_maximum.y - sprite_border * texel_size.y, sprite.texture_maximum.y };

    std::vector<sprite_vertex> vertices;

    for (std::size_t row = 0; row < 3; ++row)
    {
        for (std::size_t column = 0; column < 3; ++column)
        {
            add_quad(vertices,
                {
                    math::vec2 { screen_x[column], screen_y[row] },
                    math::vec2 { screen_x[column + 1], screen_y[row] },
                    math::vec2 { screen_x[column + 1], screen_y[row + 1] },
                    math::vec2 { screen_x[column], screen_y[row + 1] }
                },
                {
                    math::vec2 { texture_x[column], texture_y[row] },
                    math::vec2 { texture_x[column + 1], texture_y[row] },
                    math::vec2 { texture_x[column + 1], texture_y[row + 1] },
                    math::vec2 { texture_x[column], texture_y[row + 1] }
                });
        }
    }

    draw_quads(atlas, vertices);
}

void SpriteRenderer::add_quad(std::vector<sprite_vertex>& vertices, const std::array<math::vec2, 4>& positions, const std::array<math::vec2, 4>& texture_coordinates)
{
    for (std::size_t corner = 0; corner < VERTICES_PER_QUAD; ++corner)
    {
        vertices.push_back({ .position = positions[corner], .texture_coordinate = texture_coordinates[corner] });
    }
}

void SpriteRenderer::draw_quads(const SpriteAtlas& atlas, const std::span<const sprite_vertex> vertices) const
{
    m_sprite_buffer.set({ .projection = m_projection });

    atlas.bind(ATLAS_UNIT);
    m_vertex_array.bind();

    const std::size_t vertices_per_draw = m_settings.sprites_per_draw * VERTICES_PER_QUAD;

    for (std::size_t first = 0; first < vertices.size(); first += vertices_per_draw)
    {
        const std::size_t count = std::min(vertices_per_draw, vertices.size() - first);

        m_vertex_buffer.update(std::as_bytes(vertices.subspan(first, count)));

        Commands::draw_indexed(Primitive::Triangles, static_cast<GLsizei>(count / VERTICES_PER_QUAD * INDICES_PER_QUAD));
    }
}

std::vector<std::uint32_t> SpriteRenderer::quad_indices(const std::size_t quads)
{
    std::vector<std::uint32_t> indices;

    for (std::size_t quad = 0; quad < quads; ++quad)
    {
        const auto first = static_cast<std::uint32_t>(quad * VERTICES_PER_QUAD);

        // Top left, top right, bottom right, then bottom right, bottom left, top left.
        indices.insert(indices.end(), { first, first + 1, first + 2, first + 2, first + 3, first });
    }

    return indices;
}
