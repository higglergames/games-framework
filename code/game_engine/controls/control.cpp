#include "control.hpp"

namespace
{
    // Draws with the transform for the control's look inside the renderer's own, and puts that one back.
    template <typename Renderer, typename Draw>
    void draw_transformed(Renderer& renderer, const interface_transform& transform, const Draw& draw)
    {
        const interface_transform before = renderer.transform();

        renderer.set_transform(transform.inside(before));
        draw();
        renderer.set_transform(before);
    }
}

bool control_look::is_usual() const
{
    return scale == 1.0f && rotation == 0.0f && opacity == 1.0f;
}

void Control::arrange(const core::vec2& position, const core::vec2& size)
{
    m_position = position;
    m_size     = size;
}

void Control::place(const core::vec2& position)
{
    arrange(position, preferred_size());
}

void Control::place(const core::vec2& position, const core::vec2& pivot)
{
    const core::vec2 size = preferred_size();

    arrange({ std::round(position.x - size.x * pivot.x), std::round(position.y - size.y * pivot.y) }, size);
}

void Control::update(const platform::WindowInput&, std::chrono::duration<float>)
{
}

bool Control::has_mouse() const
{
    return false;
}

void Control::cancel_input()
{
}

bool Control::has_keyboard() const
{
    return false;
}

bool Control::focusable() const
{
    return false;
}

void Control::collect_focusable(std::vector<Control*>& controls)
{
    if (focusable())
    {
        controls.push_back(this);
    }
}

bool Control::use_key(platform::Key)
{
    return false;
}

bool Control::focused() const
{
    return m_focused;
}

void Control::set_focused(const bool focused)
{
    m_focused = focused;
}

void Control::set_look(const control_look& look)
{
    assert(look.scale >= 0.0f && "a control's scale can't be below 0");
    assert(look.opacity >= 0.0f && look.opacity <= 1.0f && "a control's opacity goes from 0 to 1");
    assert(std::isfinite(look.scale) && std::isfinite(look.rotation) && "a control's scale and rotation must be numbers");

    m_look = look;
}

const control_look& Control::look() const
{
    return m_look;
}

void Control::set_group(const Control* const group)
{
    m_group = group;
}

void Control::draw_sprites(SpriteRenderer& renderer) const
{
    if (m_look.is_usual())
    {
        add_sprites(renderer);
    }
    else if (m_look.scale > 0.0f && m_look.opacity > 0.0f)
    {
        draw_transformed(renderer, transform(), [&] { add_sprites(renderer); });
    }
}

void Control::draw_text(TextRenderer& renderer) const
{
    if (m_look.is_usual())
    {
        add_text(renderer);
    }
    else if (m_look.scale > 0.0f && m_look.opacity > 0.0f)
    {
        draw_transformed(renderer, transform(), [&] { add_text(renderer); });
    }
}

void Control::add_sprites(SpriteRenderer&) const
{
}

void Control::add_text(TextRenderer&) const
{
}

const core::vec2& Control::position() const
{
    return m_position;
}

const core::vec2& Control::size() const
{
    return m_size;
}

bool Control::contains(const core::vec2& point) const
{
    const std::optional<core::vec2> own = without_look(point);

    return own && covers(*own);
}

interface_transform Control::transform() const
{
    const core::vec2 pivot = m_position + core::vec2 { m_size.x * m_look.pivot.x, m_size.y * m_look.pivot.y };

    return interface_transform::around(pivot, m_look.scale, m_look.rotation, m_look.opacity);
}

std::optional<core::vec2> Control::without_look(const core::vec2& point) const
{
    const std::optional<core::vec2> outside = m_group != nullptr ? m_group->without_look(point) : point;

    if (!outside || m_look.is_usual())
    {
        return outside;
    }

    return m_look.opacity > 0.0f ? transform().undo(*outside) : std::nullopt;
}

bool Control::covers(const core::vec2& point) const
{
    return point.x >= m_position.x && point.y >= m_position.y && point.x < m_position.x + m_size.x && point.y < m_position.y + m_size.y;
}

bool Control::is_mouse_over(const platform::WindowInput& input, const bool busy) const
{
    const bool mouse_free = busy || !input.any_mouse_button_down() || input.was_mouse_button_pressed(platform::MouseButton::Left);

    const std::optional<core::vec2> mouse = mouse_position(input);

    return mouse_free && mouse && covers(*mouse);
}

std::optional<core::vec2> Control::mouse_position(const platform::WindowInput& input) const
{
    if (!input.has_mouse_position())
    {
        return std::nullopt;
    }

    const float scale = input.interface_scale();

    return without_look({ (static_cast<float>(input.mouse_x()) + 0.5f) / scale, (static_cast<float>(input.mouse_y()) + 0.5f) / scale });
}
