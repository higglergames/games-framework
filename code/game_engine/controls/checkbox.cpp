#include "checkbox.hpp"

Checkbox::Checkbox(const settings& settings, const style& style)
    : m_settings(settings)
    , m_style(style)
    , m_checked_before(settings.checked)
{
    if (style.atlas == nullptr || style.unchecked == nullptr || style.unchecked_hovered == nullptr || style.checked == nullptr || style.checked_hovered == nullptr)
    {
        throw std::runtime_error(std::format("The checkbox '{}' needs an atlas and a sprite for each state", settings.label));
    }

    // The box's size comes from one of them, so a sprite of another size would be drawn off centre and over the
    // label, or apart from it.
    for (const SpriteAtlas::sprite* sprite : { style.unchecked_hovered, style.checked, style.checked_hovered })
    {
        if (sprite->width != style.unchecked->width || sprite->height != style.unchecked->height)
        {
            throw std::runtime_error(std::format("The checkbox '{}' has sprites of different sizes: '{}' is {} x {} pixels, '{}' is {} x {}", settings.label, style.unchecked->name, style.unchecked->width, style.unchecked->height, sprite->name, sprite->width, sprite->height));
        }
    }

    if (style.font != nullptr)
    {
        m_label.emplace(*style.font, settings.label, text_alignment::left);
    }
}

core::vec2 Checkbox::preferred_size() const
{
    const auto box = box_size();

    if (!m_label || m_settings.label.empty())
    {
        return box;
    }

    const auto& label_size = m_label->size();

    return { box.x + m_style.spacing + std::ceil(label_size.x), std::max(box.y, std::ceil(label_size.y)) };
}

void Checkbox::update(const platform::WindowInput& input, const std::chrono::duration<float> elapsed)
{
    m_checked_before = m_settings.checked;

    Clickable::update(input, elapsed);
}

void Checkbox::cancel_input()
{
    Clickable::cancel_input();

    m_checked_before = m_settings.checked;
}

void Checkbox::on_clicked()
{
    m_settings.checked = !m_settings.checked;
}

void Checkbox::draw_sprites(SpriteRenderer& renderer) const
{
    // Pressed looks like hovered: the tick shows what a click will do once it is released.
    const auto hovered = state() != ClickState::Normal;

    const auto &sprite = m_settings.checked ? *(hovered ? m_style.checked_hovered : m_style.checked) : *(hovered ? m_style.unchecked_hovered : m_style.unchecked);

    // At its own size, centred down the control, on whole pixels so it stays sharp.
    const auto box = box_size();
    const core::vec2 corner { position().x, std::round(position().y + (size().y - box.y) / 2.0f) };

    renderer.add(*m_style.atlas, sprite, { .position = corner, .pivot = { 0.0f, 0.0f } });
}

void Checkbox::draw_text(TextRenderer& renderer) const
{
    if (!m_label || m_settings.label.empty())
    {
        return;
    }

    const auto& label_size = m_label->size();

    // Beside the box, centred down the control, on whole pixels so the glyphs stay sharp.
    const core::vec2 label_position
    {
        std::round(position().x + box_size().x + m_style.spacing),
        std::round(position().y + (size().y - label_size.y) / 2.0f)
    };

    renderer.add(*m_label, label_position, m_style.label_color);
}

bool Checkbox::checked() const
{
    return m_settings.checked;
}

bool Checkbox::toggled() const
{
    return m_settings.checked != m_checked_before;
}

void Checkbox::set_checked(const bool checked)
{
    m_settings.checked = checked;
    m_checked_before   = checked;
}

void Checkbox::set_label(const std::string_view label)
{
    m_settings.label = label;

    if (m_label)
    {
        m_label->set_text(label);
    }
}

core::vec2 Checkbox::box_size() const
{
    return { static_cast<float>(m_style.unchecked->width), static_cast<float>(m_style.unchecked->height) };
}
