#include "sprite_renderer.hpp"

#include "math/functions.hpp"

constexpr graphics::opengl::GLuint POSITION_LOCATION           = 0;
constexpr graphics::opengl::GLuint TEXTURE_COORDINATE_LOCATION = 1;
constexpr graphics::opengl::GLuint OPACITY_LOCATION            = 2;

SpriteRenderer::SpriteRenderer(const settings& settings)
    : m_sprites(std::array
        {
            graphics::opengl::vertex_array_attribute { .location = POSITION_LOCATION, .components = 2, .type = graphics::opengl::GL_FLOAT, .normalized = graphics::opengl::GL_FALSE, .offset = offsetof(sprite_vertex, position) },
            graphics::opengl::vertex_array_attribute { .location = TEXTURE_COORDINATE_LOCATION, .components = 2, .type = graphics::opengl::GL_FLOAT, .normalized = graphics::opengl::GL_FALSE, .offset = offsetof(sprite_vertex, texture_coordinate) },
            graphics::opengl::vertex_array_attribute { .location = OPACITY_LOCATION, .components = 1, .type = graphics::opengl::GL_FLOAT, .normalized = graphics::opengl::GL_FALSE, .offset = offsetof(sprite_vertex, opacity) }
        },
        ShaderBindings::SPRITE_ATLAS_UNIT, settings.sprite_capacity, QuadUpload::EveryDraw)
    , m_sprite_buffer(ShaderBindings::SPRITE_BLOCK)
{
}

void SpriteRenderer::set_viewport_size(const int width, const int height, const float interface_scale)
{
    // Only here, as it changes only with the size or scale, rather than with every draw.
    m_sprite_buffer.set({ .projection = ScreenQuads::projection(static_cast<float>(width) / interface_scale, static_cast<float>(height) / interface_scale) });
}

void SpriteRenderer::set_transform(const interface_transform& transform)
{
    m_transform = transform;
}

const interface_transform& SpriteRenderer::transform() const
{
    return m_transform;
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
        const float cosine = math::cos(placement.rotation);
        const float sine   = math::sin(placement.rotation);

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

    // Where the three columns and rows start and end on the screen.
    const std::array screen_x { position.x, position.x + border_across, position.x + size.x - border_across, position.x + size.x };
    const std::array screen_y { position.y, position.y + border_down, position.y + size.y - border_down, position.y + size.y };

    const core::vec2 texel_size
    {
        (sprite.texture_maximum.x - sprite.texture_minimum.x) / static_cast<float>(sprite.width),
        (sprite.texture_maximum.y - sprite.texture_minimum.y) / static_cast<float>(sprite.height)
    };

    // The middle column and row, which are stretched, start and end half a texel in, at the centres of their outer
    // texels. On the line between two texels, smooth filtering mixes them evenly, and stretching would spread that
    // mix of the border's colour into the middle over many pixels. A middle narrower than a texel is its centre. The
    // corners and edges, drawn at their size, keep to the lines.
    const float middle_left   = sprite.texture_minimum.x + sprite_border * texel_size.x;
    const float middle_right  = sprite.texture_maximum.x - sprite_border * texel_size.x;
    const float middle_top    = sprite.texture_minimum.y + sprite_border * texel_size.y;
    const float middle_bottom = sprite.texture_maximum.y - sprite_border * texel_size.y;

    // A texel and the middle go the same way, from minimum to maximum, so the signs agree.
    const float inset_x = (std::abs(texel_size.x) <= std::abs(middle_right - middle_left) ? texel_size.x : middle_right - middle_left) / 2.0f;
    const float inset_y = (std::abs(texel_size.y) <= std::abs(middle_bottom - middle_top) ? texel_size.y : middle_bottom - middle_top) / 2.0f;

    // Where each column and row starts and ends in the texture.
    const std::array texture_x_start { sprite.texture_minimum.x, middle_left + inset_x, middle_right };
    const std::array texture_x_end   { middle_left, middle_right - inset_x, sprite.texture_maximum.x };
    const std::array texture_y_start { sprite.texture_minimum.y, middle_top + inset_y, middle_bottom };
    const std::array texture_y_end   { middle_top, middle_bottom - inset_y, sprite.texture_maximum.y };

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
                    core::vec2 { texture_x_start[column], texture_y_start[row] },
                    core::vec2 { texture_x_end[column], texture_y_start[row] },
                    core::vec2 { texture_x_end[column], texture_y_end[row] },
                    core::vec2 { texture_x_start[column], texture_y_end[row] }
                },
                1.0f);
        }
    }
}

void SpriteRenderer::begin_frame()
{
    m_sprites.begin_frame();
}

void SpriteRenderer::draw()
{
    m_sprites.draw();
}

void SpriteRenderer::add_quad(const SpriteAtlas& atlas, const std::array<core::vec2, 4>& positions, const std::array<core::vec2, 4>& texture_coordinates, const float opacity)
{
    m_sprites.add(atlas,
    {
        sprite_vertex { .position = m_transform.apply(positions[0]), .texture_coordinate = texture_coordinates[0], .opacity = opacity * m_transform.opacity },
        sprite_vertex { .position = m_transform.apply(positions[1]), .texture_coordinate = texture_coordinates[1], .opacity = opacity * m_transform.opacity },
        sprite_vertex { .position = m_transform.apply(positions[2]), .texture_coordinate = texture_coordinates[2], .opacity = opacity * m_transform.opacity },
        sprite_vertex { .position = m_transform.apply(positions[3]), .texture_coordinate = texture_coordinates[3], .opacity = opacity * m_transform.opacity }
    });
}
