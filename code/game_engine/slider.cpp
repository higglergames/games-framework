#include "slider.hpp"

namespace
{
    // The value as it would be written in the code: 0.05f is a little more than 0.05, and this gives 0.05 itself,
    // as nearly as a double can. Stepping with these keeps the float noise of 0.05f out of the values.
    double as_written(const float value)
    {
        std::array<char, 32> text { };

        const std::to_chars_result written = std::to_chars(text.data(), text.data() + text.size(), value);

        double read { };
        std::from_chars(text.data(), written.ptr, read);

        return read;
    }
}

Slider::Slider(const settings& settings, const style& style)
    : m_settings(settings)
    , m_style(style)
{
    if (style.atlas == nullptr || style.track == nullptr || style.fill == nullptr || style.handle == nullptr || style.handle_hovered == nullptr)
    {
        throw std::runtime_error("A slider needs an atlas, and sprites for its track, fill and handle");
    }

    if (!(settings.maximum > settings.minimum))
    {
        throw std::runtime_error(std::format("A slider's range from {} to {} is empty", settings.minimum, settings.maximum));
    }

    m_settings.value = kept_in_range(settings.value);
}

core::vec2 Slider::preferred_size() const
{
    const auto handle_height = static_cast<float>(m_style.handle->height);
    const auto track_height  = static_cast<float>(m_style.track->height);

    return
    {
        std::max(m_settings.minimum_size.x, static_cast<float>(m_style.handle->width) * 2.0f),
        std::max({ m_settings.minimum_size.y, handle_height, track_height })
    };
}

void Slider::update(const platform::WindowInput& input)
{
    // A mouse button held down since before the mouse came over the slider is dragging something else, such as
    // the camera, which the slider leaves alone, as Clickable does.
    const bool mouse_free = m_dragging || !input.any_mouse_button_down() || input.was_mouse_button_pressed(platform::MouseButton::Left);

    const std::optional<core::vec2> mouse = mouse_position(input);

    m_hovered = mouse_free && mouse && contains(*mouse);
    m_changed = false;

    if (m_hovered && input.was_mouse_button_pressed(platform::MouseButton::Left))
    {
        m_dragging = true;
    }

    if (m_dragging && !input.is_mouse_button_down(platform::MouseButton::Left))
    {
        m_dragging = false;
    }

    if (m_dragging && mouse)
    {
        change_to(value_at(mouse->x));
    }
    else if (m_hovered && input.wheel_delta() != 0.0f)
    {
        change_to(m_settings.value + input.wheel_delta() * m_settings.wheel_step * (m_settings.maximum - m_settings.minimum));
    }
}

bool Slider::has_mouse() const
{
    return m_hovered || m_dragging;
}

void Slider::cancel_input()
{
    m_hovered  = false;
    m_dragging = false;
    m_changed  = false;
}

void Slider::draw_sprites(const SpriteRenderer& renderer) const
{
    const SpriteAtlas::sprite& handle = *(has_mouse() ? m_style.handle_hovered : m_style.handle);

    const auto  track_height = static_cast<float>(m_style.track->height);
    const float middle       = position().y + size().y / 2.0f;
    const float handle_x     = std::round(std::lerp(left_end(), right_end(), fraction()));

    // On whole pixels, so the sprites stay sharp.
    const core::vec2 track_corner { position().x, std::round(middle - track_height / 2.0f) };

    renderer.draw_sliced(*m_style.atlas, *m_style.track, track_corner, { size().x, track_height }, m_style.border);

    // The fill reaches into the handle, so its rounded end hides under it.
    if (const float fill_width = handle_x - position().x; fill_width > 0.0f)
    {
        renderer.draw_sliced(*m_style.atlas, *m_style.fill, track_corner, { fill_width, track_height }, m_style.border);
    }

    const core::vec2 handle_corner
    {
        std::round(handle_x - static_cast<float>(handle.width) / 2.0f),
        std::round(middle - static_cast<float>(handle.height) / 2.0f)
    };

    renderer.draw(*m_style.atlas, handle, { .position = handle_corner, .pivot = { 0.0f, 0.0f } });
}

float Slider::value() const
{
    return m_settings.value;
}

float Slider::fraction() const
{
    return (m_settings.value - m_settings.minimum) / (m_settings.maximum - m_settings.minimum);
}

void Slider::set_value(const float value)
{
    m_settings.value = kept_in_range(value);
}

bool Slider::changed() const
{
    return m_changed;
}

bool Slider::dragging() const
{
    return m_dragging;
}

void Slider::on_change(std::function<void(float)> action)
{
    if (action)
    {
        m_change_actions.push_back(std::move(action));
    }
}

float Slider::kept_in_range(const float value) const
{
    float kept = std::clamp(value, m_settings.minimum, m_settings.maximum);

    if (m_settings.step > 0.0f)
    {
        // A step such as 0.05f isn't exactly 0.05, so 7 steps of it make 0.35000002, which is saved as such.
        // Stepping with the values as written gives the float nearest to the value meant, 0.35.
        const double minimum = as_written(m_settings.minimum);
        const double step    = as_written(m_settings.step);
        const double steps   = std::round((kept - minimum) / step);

        kept = std::clamp(static_cast<float>(minimum + steps * step), m_settings.minimum, m_settings.maximum);
    }

    return kept;
}

float Slider::value_at(const float x) const
{
    const float length = right_end() - left_end();
    const float amount = length > 0.0f ? std::clamp((x - left_end()) / length, 0.0f, 1.0f) : 0.0f;

    return std::lerp(m_settings.minimum, m_settings.maximum, amount);
}

float Slider::left_end() const
{
    return position().x + static_cast<float>(m_style.handle->width) / 2.0f;
}

float Slider::right_end() const
{
    return position().x + size().x - static_cast<float>(m_style.handle->width) / 2.0f;
}

void Slider::change_to(const float value)
{
    const float kept = kept_in_range(value);

    if (kept == m_settings.value)
    {
        return;
    }

    m_settings.value = kept;
    m_changed        = true;

    for (const std::function<void(float)>& action : m_change_actions)
    {
        action(kept);
    }
}
