#include "status_text.hpp"

namespace
{
    // How long frames are counted for at a time.
    constexpr std::chrono::duration<float> FRAME_RATE_PERIOD { 0.5f };

    // In linear color.
    constexpr core::rgb TEXT_COLOR   { 1.0f, 1.0f, 1.0f };
    constexpr core::rgb SHADOW_COLOR { 0.0f, 0.0f, 0.0f };

    constexpr core::vec2 STATUS_POSITION { 16.0f, 12.0f };
    constexpr core::vec2 SHADOW_OFFSET   { 1.0f, 1.0f };

    // How far the label is kept from the window's edges.
    constexpr float LABEL_MARGIN = 4.0f;
}

StatusText::StatusText(const FontAtlas* font)
{
    if (font != nullptr)
    {
        m_status.emplace(*font, "", text_alignment::left);
        m_label.emplace(*font, "", text_alignment::left);
    }
}

void StatusText::count_frame(const std::chrono::steady_clock::time_point now)
{
    ++m_frame_count;

    if (const std::chrono::duration<float> counted = now - m_count_start; counted >= FRAME_RATE_PERIOD)
    {
        m_frames_per_second = static_cast<float>(m_frame_count) / counted.count();
        m_frame_count       = 0;
        m_count_start       = now;
    }
}

void StatusText::restart_count(const std::chrono::steady_clock::time_point now)
{
    m_count_start = now;
    m_frame_count = 0;
}

void StatusText::add_status(TextRenderer& renderer, const std::string_view lines)
{
    if (!m_status)
    {
        return;
    }

    m_status->set_text(std::format("{:.0f} FPS\n{}", m_frames_per_second, lines));

    add_with_shadow(renderer, *m_status, STATUS_POSITION);
}

void StatusText::add_label(TextRenderer& renderer, const std::string_view text, const core::vec2& anchor, const core::vec2& window_size)
{
    if (!m_label)
    {
        return;
    }

    m_label->set_text(text);

    const core::vec2 size = m_label->size();
    const core::vec2 offset { 14.0f, -14.0f - size.y };

    const core::vec2 position
    {
        std::clamp(anchor.x + offset.x, LABEL_MARGIN, std::max(LABEL_MARGIN, window_size.x - size.x - LABEL_MARGIN)),
        std::clamp(anchor.y + offset.y, LABEL_MARGIN, std::max(LABEL_MARGIN, window_size.y - size.y - LABEL_MARGIN))
    };

    add_with_shadow(renderer, *m_label, position);
}

void StatusText::add_with_shadow(TextRenderer& renderer, const TextLayout& layout, const core::vec2& position)
{
    renderer.add(layout, position + SHADOW_OFFSET, SHADOW_COLOR);
    renderer.add(layout, position, TEXT_COLOR);
}
