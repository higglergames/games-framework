#include "star_demo.hpp"

#include "core/logger.hpp"
#include "math/constants.hpp"

namespace
{
    constexpr float SLOWEST_SPEED = 1.0f / 16.0f;
    constexpr float FASTEST_SPEED = 4.0f;

    constexpr std::string_view DEFAULT_NAME = "The star";

    // How far the panels and the star are kept from the window's edges.
    constexpr float MARGIN = 16.0f;

    // Buttons in a row are at least this size, so short labels give buttons of the same size.
    constexpr core::vec2 ROW_BUTTON_SIZE { 100.0f, 36.0f };

    // A fixed seed, like the snow's, so the sparkles fly the same way each run.
    constexpr std::uint32_t SPARKLES_SEED = 7;
}

StarDemo::StarDemo(const style& style, const sounds& sounds)
    : m_style(style)
    , m_icons_panel(style.atlas->find("ui/panel"))
    , m_heart(style.atlas->find("icons/heart"))
    , m_coin(style.atlas->find("icons/coin"))
    , m_gem(style.atlas->find("icons/gem"))
    , m_star(style.atlas->find("icons/star"))
    , m_panel
    {
        {
            .direction  = layout_direction::vertical,
            .alignment  = layout_alignment::centre,
            .spacing    = 10.0f,
            .padding    = { 16.0f, 14.0f },
            .atlas      = style.atlas,
            .background = &style.atlas->find("ui/panel"),
            .border     = 10.0f
        }
    }
    , m_sparkles
    {
        *style.atlas,
        { &m_star, &m_coin, &m_gem },
        {
            .flight =
            {
                .velocity_minimum = { -140.0f, -380.0f },
                .velocity_maximum = {   10.0f, -260.0f },
                .spin_minimum     = -4.0f,
                .spin_maximum     =  4.0f,
                .drag             = 0.5f,
                .rate             = 6.0f,
                .lifetime         = 4.0f,
                .rest_time        = 1.0f,
                .fade_time        = 0.6f
            },
            .scale_minimum = 0.25f,
            .scale_maximum = 0.45f,
            .gravity       = 700.0f,
            .floor         = [this](float)
            {
                return m_window_size.y;
            }
        },
        SPARKLES_SEED
    }
{
    const LayoutGroup::settings button_row { .direction = layout_direction::horizontal, .spacing = 8.0f };

    if (style.font != nullptr)
    {
        m_title_label = &m_panel.add<Label>(Label::settings { .text = std::string { DEFAULT_NAME } }, Label::style { .font = style.font, .color = { 1.0f, 0.85f, 0.3f } });

        const TextField::style text_field_style
        {
            .atlas   = style.atlas,
            .normal  = &style.atlas->find("ui/text_field"),
            .focused = &style.atlas->find("ui/text_field_focused"),
            .caret   = &style.atlas->find("ui/pixel"),
            .font    = style.font
        };

        LayoutGroup& name_row = m_panel.add<LayoutGroup>(button_row);

        m_name_field    = &name_row.add<TextField>(TextField::settings { .placeholder = "Name the star", .maximum_length = 32, .minimum_size = { 150.0f, 36.0f } }, text_field_style);
        m_rename_button = &name_row.add<Button>(Button::settings { .label = "Rename", .minimum_size = { 90.0f, 36.0f } }, style.button);
    }

    LayoutGroup& spin_row = m_panel.add<LayoutGroup>(button_row);

    m_spin_button    = &spin_row.add<Button>(Button::settings { .label = "Stop", .minimum_size = ROW_BUTTON_SIZE }, style.button);
    m_reverse_button = &spin_row.add<Button>(Button::settings { .label = "Reverse", .minimum_size = ROW_BUTTON_SIZE }, style.button);

    if (style.font != nullptr)
    {
        m_speed_label = &m_panel.add<Label>(Label::settings { .text = speed_text() }, Label::style { .font = style.font });
    }

    LayoutGroup& speed_row = m_panel.add<LayoutGroup>(button_row);

    m_slower_button = &speed_row.add<Button>(Button::settings { .label = "Slower", .minimum_size = ROW_BUTTON_SIZE }, style.button);
    m_faster_button = &speed_row.add<Button>(Button::settings { .label = "Faster", .minimum_size = ROW_BUTTON_SIZE }, style.button);

    // Lined up on the left, in their own column.
    LayoutGroup& options_column = m_panel.add<LayoutGroup>(LayoutGroup::settings { .direction = layout_direction::vertical, .alignment = layout_alignment::start, .spacing = 6.0f });

    m_show_icons  = &options_column.add<Checkbox>(Checkbox::settings { .label = "Show the icons", .checked = true }, style.checkbox);
    m_show_status = &options_column.add<Checkbox>(Checkbox::settings { .label = "Show the status", .checked = true }, style.checkbox);

    if (sounds.audio != nullptr && sounds.click != nullptr)
    {
        for (Button* button : { m_rename_button, m_spin_button, m_reverse_button, m_slower_button, m_faster_button })
        {
            if (button != nullptr)
            {
                button->on_click([audio = sounds.audio, click = sounds.click] { audio->play(*click, { }); });
            }
        }
    }

    if (sounds.audio != nullptr && sounds.toggle != nullptr)
    {
        for (Checkbox* checkbox : { m_show_icons, m_show_status })
        {
            checkbox->on_click([audio = sounds.audio, toggle = sounds.toggle] { audio->play(*toggle, { }); });
        }
    }
}

void StarDemo::arrange_again()
{
    m_panel_changed = true;
}

void StarDemo::update(const platform::WindowInput& input, const std::chrono::duration<float> elapsed, const core::vec2& window_size, const bool take_input)
{
    m_window_size = window_size;

    // Before it takes the mouse, so the mouse is checked against where the panel is now.
    arrange_panel();

    if (take_input)
    {
        m_panel.update(input, elapsed);
    }

    follow_controls();
    arrange_panel();

    if (m_spinning)
    {
        m_angle = std::fmod(m_angle + m_direction * elapsed.count() * m_speed * 2.0f * math::pi, 2.0f * math::pi);
    }

    // From the star, which moves with the bottom right corner of the window.
    m_sparkles.set_position(star_position());
    m_sparkles.update(elapsed);
}

bool StarDemo::has_mouse() const
{
    return m_panel.has_mouse();
}

bool StarDemo::has_keyboard() const
{
    return m_panel.has_keyboard();
}

void StarDemo::cancel_input()
{
    m_panel.cancel_input();
}

bool StarDemo::shows_status() const
{
    return m_show_status->checked();
}

void StarDemo::draw_sprites(SpriteRenderer& renderer) const
{
    if (m_show_icons->checked())
    {
        const core::vec2 corner = icons_corner();
        const float      middle = corner.y + static_cast<float>(m_icons_panel.height) / 2.0f;

        const std::array<SpriteRenderer::sprite_draw, 5> icons
        {{
            { .sprite = &m_icons_panel, .placement = { .position = corner, .pivot = { 0.0f, 0.0f } } },
            { .sprite = &m_heart,       .placement = { .position = { corner.x + 40.0f, middle } } },
            { .sprite = &m_coin,        .placement = { .position = { corner.x + 100.0f, middle } } },
            { .sprite = &m_gem,         .placement = { .position = { corner.x + 160.0f, middle } } },
            { .sprite = &m_star,        .placement = { .position = star_position(), .rotation = m_angle } }
        }};

        renderer.add(*m_style.atlas, icons);
        m_sparkles.draw(renderer);
    }

    m_panel.draw_sprites(renderer);
}

void StarDemo::draw_text(TextRenderer& renderer) const
{
    m_panel.draw_text(renderer);
}

void StarDemo::follow_controls()
{
    if (m_name_field != nullptr && (m_name_field->submitted() || m_rename_button->clicked()))
    {
        const std::string name = m_name_field->text();

        m_title_label->set_text(name.empty() ? std::string { DEFAULT_NAME } : name);
        m_panel_changed = true;

        core::Logger::info("Named the star '{}'", name);
    }

    if (m_spin_button->clicked())
    {
        m_spinning = !m_spinning;
        m_spin_button->set_label(m_spinning ? "Stop" : "Spin");
        m_panel_changed = true;
    }

    if (m_reverse_button->clicked())
    {
        m_direction = -m_direction;
    }

    if (m_slower_button->clicked() || m_faster_button->clicked())
    {
        m_speed = std::clamp(m_slower_button->clicked() ? m_speed / 2.0f : m_speed * 2.0f, SLOWEST_SPEED, FASTEST_SPEED);

        if (m_speed_label != nullptr)
        {
            m_speed_label->set_text(speed_text());
            m_panel_changed = true;
        }
    }
}

void StarDemo::arrange_panel()
{
    if (!m_panel_changed)
    {
        return;
    }

    const core::vec2 size = m_panel.preferred_size();

    m_panel.arrange({ m_window_size.x - MARGIN - size.x, MARGIN }, size);

    m_panel_changed = false;
}

std::string StarDemo::speed_text() const
{
    return std::format("{:g} turns per second", m_speed);
}

core::vec2 StarDemo::icons_corner() const
{
    return { MARGIN, m_window_size.y - MARGIN - static_cast<float>(m_icons_panel.height) };
}

core::vec2 StarDemo::star_position() const
{
    return
    {
        m_window_size.x - MARGIN - static_cast<float>(m_star.width) / 2.0f,
        icons_corner().y + static_cast<float>(m_icons_panel.height) / 2.0f
    };
}
