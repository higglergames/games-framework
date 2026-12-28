#include "options_menu.hpp"

#include "text_layout.hpp"

#include "math/constants.hpp"

namespace
{
    // The names of the volumes, which also set how wide the names' column is.
    constexpr std::array<std::string_view, 3> VOLUME_NAMES { "Master", "Music", "Effects" };

    // The widest value shown.
    constexpr std::string_view WIDEST_VALUE = "100%";

    // Volumes move in steps of 5%.
    constexpr float VOLUME_STEP = 0.05f;

    // The least time between two of the effects volume's clicks. A drag moves it a step most frames, and a click
    // each time would pile up voices.
    constexpr std::chrono::duration<float> EFFECTS_CLICK_INTERVAL { 0.15f };

    // The panel starts at this scale when the menu opens, and takes this long to get into place.
    constexpr float                        OPENING_SCALE = 0.8f;
    constexpr std::chrono::duration<float> OPENING_TIME { 0.2f };

    // The click's volume. Centred, as it is, each side plays at 0.71 of it, so this keeps it as loud as it was.
    constexpr auto CLICK_VOLUME = math::sqrt2;
}

OptionsMenu::OptionsMenu(Audio& audio, const style& style, const settings& settings)
    : m_audio(audio)
    , m_style(style)
    , m_settings(settings)
    , m_panel
    {
        {
            .direction      = layout_direction::vertical,
            .alignment      = layout_alignment::centre,
            .spacing        = 12.0f,
            .padding        = { 24.0f, 20.0f },
            .atlas          = style.atlas,
            .background     = style.panel,
            .border         = style.panel_border,
            .keyboard_focus = true
        }
    }
    , m_growth(0.0f, 1.0f, { .duration = OPENING_TIME, .easing = Easing::CubicOut })
{
    if (style.atlas == nullptr || style.panel == nullptr)
    {
        throw std::runtime_error("The options menu needs an atlas and a panel sprite");
    }

    // The rows are as tall as a slider's handle, or the text if that is taller.
    m_row_height = static_cast<float>(style.slider.handle != nullptr ? style.slider.handle->height : 0);

    if (style.font != nullptr)
    {
        for (const std::string_view name : VOLUME_NAMES)
        {
            const TextLayout layout { *style.font, name, text_alignment::left };

            m_name_width = std::max(m_name_width, std::ceil(layout.size().x));
            m_row_height = std::max(m_row_height, std::ceil(layout.size().y));
        }

        m_value_width = std::ceil(TextLayout { *style.font, WIDEST_VALUE, text_alignment::left }.size().x);

        m_panel.add<Label>(Label::settings { .text = settings.title }, Label::style { .font = style.font, .color = style.title_color });
    }

    add_volume_row(VOLUME_NAMES[0], audio.volume(), [this](const float volume) { m_audio.set_volume(volume); });
    add_volume_row(VOLUME_NAMES[1], audio.music_volume(), [this](const float volume) { m_audio.set_music_volume(volume); });

    Slider& effects_slider = add_volume_row(VOLUME_NAMES[2], audio.sound_volume(), [this](const float volume) { m_audio.set_sound_volume(volume); });

    // To hear how loud effects are now. Only when it moves, not when the row is made, and played by update.
    effects_slider.on_change([this](float) { m_effects_click_wanted = true; });

    m_fullscreen_checkbox = &m_panel.add<Checkbox>(Checkbox::settings { .label = "Fullscreen", .checked = settings.fullscreen }, style.checkbox);
    m_fullscreen_checkbox->on_click([this] { play(m_settings.toggle_sound); });

    LayoutGroup& button_row = m_panel.add<LayoutGroup>(LayoutGroup::settings { .direction = layout_direction::horizontal, .spacing = 12.0f });

    m_back_button = &button_row.add<Button>(Button::settings { .label = "Back", .minimum_size = { 110.0f, 36.0f } }, style.button);
    m_quit_button = &button_row.add<Button>(Button::settings { .label = "Quit", .minimum_size = { 110.0f, 36.0f } }, style.button);

    for (Button* button : { m_back_button, m_quit_button })
    {
        button->on_click([this] { play(m_settings.click_sound); });
    }
}

// Opening and closing let go of the mouse, so a button still held down when the menu closed doesn't click when it
// opens again. The panel is placed at once, so a frame drawn before the next update, such as when a button's action
// opens the menu, shows the start of its growth rather than where it was last.
void OptionsMenu::open()
{
    m_open = true;
    m_panel.cancel_input();

    m_growth.restart();
    show_growth();

    m_arranged_for.reset();

    if (m_window_size)
    {
        place_panel(*m_window_size);
    }
}

void OptionsMenu::close()
{
    m_open = false;
    m_panel.cancel_input();

    m_effects_click_wanted = false;
}

bool OptionsMenu::is_open() const
{
    return m_open;
}

void OptionsMenu::update(const platform::WindowInput& input, const std::chrono::duration<float> elapsed, const core::vec2& window_size)
{
    m_quit_requested = false;
    m_window_size    = window_size;

    if (!m_open)
    {
        return;
    }

    // Only when it opens or the window changes size: its own size doesn't change with the values, since their
    // column is as wide as the widest.
    if (!m_arranged_for || m_arranged_for->x != window_size.x || m_arranged_for->y != window_size.y)
    {
        place_panel(window_size);
    }

    m_growth.update(elapsed);
    show_growth();

    m_panel.update(input, elapsed);

    // The first change clicks at once, and later ones at most every interval. A change within the interval clicks
    // when it ends, so the last volume of a drag is always heard.
    m_since_effects_click += elapsed;

    if (m_effects_click_wanted && m_since_effects_click >= EFFECTS_CLICK_INTERVAL)
    {
        play(m_settings.click_sound);

        m_effects_click_wanted = false;
        m_since_effects_click  = { };
    }

    if (m_back_button->clicked())
    {
        close();
    }

    m_quit_requested = m_quit_button->clicked();
}

void OptionsMenu::place_panel(const core::vec2& window_size)
{
    m_panel.place(window_size * 0.5f, { 0.5f, 0.5f });

    m_arranged_for = window_size;
}

void OptionsMenu::show_growth()
{
    const float growth = m_growth.value();

    m_panel.set_look({ .scale = std::lerp(OPENING_SCALE, 1.0f, growth), .opacity = growth });
}

bool OptionsMenu::quit_requested() const
{
    return m_quit_requested;
}

bool OptionsMenu::fullscreen_toggled() const
{
    return m_fullscreen_checkbox->toggled();
}

bool OptionsMenu::fullscreen() const
{
    return m_fullscreen_checkbox->checked();
}

void OptionsMenu::set_fullscreen(const bool fullscreen)
{
    m_fullscreen_checkbox->set_checked(fullscreen);
}

bool OptionsMenu::has_input() const
{
    return m_open;
}

void OptionsMenu::draw_sprites(SpriteRenderer& renderer, const core::vec2& window_size) const
{
    if (!m_open)
    {
        return;
    }

    if (m_style.shade != nullptr)
    {
        const core::vec2 scale { window_size.x / static_cast<float>(m_style.shade->width), window_size.y / static_cast<float>(m_style.shade->height) };

        renderer.add(*m_style.atlas, *m_style.shade, { .position = { 0.0f, 0.0f }, .scale = scale, .pivot = { 0.0f, 0.0f }, .opacity = m_growth.value() });
    }

    m_panel.draw_sprites(renderer);
}

void OptionsMenu::draw_text(TextRenderer& renderer) const
{
    if (m_open)
    {
        m_panel.draw_text(renderer);
    }
}

Slider& OptionsMenu::add_volume_row(const std::string_view name, const float volume, std::function<void(float)> set)
{
    LayoutGroup& row = m_panel.add<LayoutGroup>(LayoutGroup::settings { .direction = layout_direction::horizontal, .alignment = layout_alignment::centre, .spacing = 16.0f });

    if (m_style.font != nullptr)
    {
        row.add<Label>(Label::settings { .text = std::string { name }, .minimum_size = { m_name_width, m_row_height } }, Label::style { .font = m_style.font, .color = m_style.text_color });
    }

    volume_row added;

    added.slider = &row.add<Slider>(Slider::settings { .value = volume, .step = VOLUME_STEP, .wheel_step = VOLUME_STEP, .minimum_size = { m_settings.slider_width, m_row_height } }, m_style.slider);

    if (m_style.font != nullptr)
    {
        added.value = &row.add<Label>(Label::settings { .alignment = text_alignment::right, .minimum_size = { m_value_width, m_row_height } }, Label::style { .font = m_style.font, .color = m_style.text_color });
    }

    show_value(added);

    set(added.slider->value());

    added.slider->on_change([added, set = std::move(set)](const float value)
    {
        set(value);
        show_value(added);
    });

    return *added.slider;
}

void OptionsMenu::show_value(const volume_row& row)
{
    if (row.value != nullptr)
    {
        row.value->set_text(std::format("{:.0f}%", row.slider->value() * 100.0f));
    }
}

void OptionsMenu::play(const Sound* sound) const
{
    if (sound != nullptr)
    {
        m_audio.play(*sound, { .volume = CLICK_VOLUME });
    }
}
