#include "text_field.hpp"

#include "core/utf8.hpp"

TextField::TextField(const settings& settings, const style& style)
    : m_settings(settings)
    , m_style(style)
    , m_visible_text(font_of(style), "", text_alignment::left)
    , m_placeholder(font_of(style), settings.placeholder, text_alignment::left)
{
    if (style.atlas == nullptr || style.normal == nullptr || style.focused == nullptr || style.caret == nullptr)
    {
        throw std::runtime_error("A text field needs an atlas and its sprites");
    }

    set_text(settings.text);
}

core::vec2 TextField::preferred_size() const
{
    return
    {
        m_settings.minimum_size.x,
        std::max(m_settings.minimum_size.y, std::ceil(m_style.font->line_height()) + 2.0f * m_style.padding.y)
    };
}

void TextField::arrange(const core::vec2& position, const core::vec2& size)
{
    Control::arrange(position, size);

    scroll();
    lay_out_visible_text();
}

void TextField::update(const platform::WindowInput& input, const std::chrono::duration<float> elapsed)
{
    m_submitted = false;
    m_changed   = false;

    const std::chrono::duration<float> blink = 2.0f * m_style.caret_blink;

    // A caret that doesn't blink needs no time kept.
    if (blink > std::chrono::duration<float>::zero())
    {
        m_since_caret_moved += elapsed;
        m_since_caret_moved  = std::chrono::duration<float> { std::fmod(m_since_caret_moved.count(), blink.count()) };
    }

    const std::optional<core::vec2> mouse = mouse_position(input);

    // A button pressed on the field keeps it while held, so the drag doesn't reach what is behind it.
    m_hovered = is_mouse_over(input, m_hovered);

    if (input.was_mouse_button_pressed(platform::MouseButton::Left))
    {
        if (m_hovered)
        {
            focus();

            m_caret = caret_index_at(mouse->x);
            show_caret();
        }
        else
        {
            unfocus();
        }
    }

    if (m_focused)
    {
        edit(input);
    }

    scroll();
    lay_out_visible_text();
}

bool TextField::has_mouse() const
{
    return m_hovered;
}

void TextField::cancel_input()
{
    m_hovered   = false;
    m_submitted = false;
    m_changed   = false;
}

bool TextField::has_keyboard() const
{
    return m_focused;
}

void TextField::add_sprites(SpriteRenderer& renderer) const
{
    renderer.add_sliced(*m_style.atlas, m_focused ? *m_style.focused : *m_style.normal, position(), size(), m_style.border);

    // On for one blink period, then off for one. Always on with no period, of 0 or less.
    const bool caret_shown = m_style.caret_blink <= std::chrono::duration<float>::zero() || m_since_caret_moved < m_style.caret_blink;

    if (m_focused && caret_shown)
    {
        const core::vec2 text_corner = text_position();

        // A little shorter than the line, about as tall as capitals and descenders.
        const float caret_inset = std::round(m_style.font->line_height() / 8.0f);

        const core::vec2 caret_corner { std::round(text_corner.x + text_width(m_first_visible, m_caret)), text_corner.y + caret_inset };

        renderer.add_sliced(*m_style.atlas, *m_style.caret, caret_corner, { m_style.caret_width, std::round(m_style.font->line_height()) - 2.0f * caret_inset }, 0.0f);
    }
}

void TextField::add_text(TextRenderer& renderer) const
{
    if (!m_text.empty())
    {
        renderer.add(m_visible_text, text_position(), m_style.text_color);
    }
    else if (!m_focused)
    {
        renderer.add(m_placeholder, text_position(), m_style.placeholder_color);
    }
}

const std::string& TextField::text() const
{
    return m_settings.text;
}

void TextField::set_text(const std::string_view text)
{
    m_text = core::utf8::decode(text);

    // The same ones that typing drops: those below the space, and Delete.
    std::erase_if(m_text, [](const char32_t character) { return character < U' ' || character == U'\x7F'; });

    if (m_text.size() > m_settings.maximum_length)
    {
        m_text.resize(m_settings.maximum_length);
    }

    m_caret         = m_text.size();
    m_first_visible = 0;
    m_text_changed  = true;

    keep_text();

    scroll();
    lay_out_visible_text();
}

bool TextField::submitted() const
{
    return m_submitted;
}

bool TextField::changed() const
{
    return m_changed;
}

void TextField::focus()
{
    m_focused = true;
    show_caret();
}

void TextField::unfocus()
{
    m_focused = false;
}

void TextField::edit(const platform::WindowInput& input)
{
    using platform::Key;

    const std::size_t caret_before = m_caret;

    if (input.was_key_pressed(Key::Escape))
    {
        unfocus();
        return;
    }

    if (input.was_key_pressed(Key::Enter))
    {
        m_submitted = true;
    }

    // In the order they were typed, so on a slow frame Backspace and then "x" leaves the "x".
    for (const platform::keystroke& keystroke : input.keystrokes())
    {
        if (const char32_t* character = std::get_if<char32_t>(&keystroke))
        {
            type(*character);
        }
        else
        {
            press(std::get<Key>(keystroke), input.is_key_down(Key::Control));
        }
    }

    if (m_changed)
    {
        keep_text();
    }

    if (m_changed || m_caret != caret_before)
    {
        show_caret();
    }

    m_text_changed = m_text_changed || m_changed;
}

void TextField::type(const char32_t character)
{
    if (m_text.size() < m_settings.maximum_length)
    {
        m_text.insert(m_caret, 1, character);
        ++m_caret;
        m_changed = true;
    }
}

void TextField::press(const platform::Key key, const bool by_word)
{
    using platform::Key;

    switch (key)
    {
        case Key::Backspace:
            if (m_caret > 0)
            {
                m_text.erase(m_caret - 1, 1);
                --m_caret;
                m_changed = true;
            }
            break;

        case Key::Delete:
            if (m_caret < m_text.size())
            {
                m_text.erase(m_caret, 1);
                m_changed = true;
            }
            break;

        case Key::Left:
            if (m_caret > 0)
            {
                m_caret = by_word ? previous_word_start() : m_caret - 1;
            }
            break;

        case Key::Right:
            if (m_caret < m_text.size())
            {
                m_caret = by_word ? next_word_end() : m_caret + 1;
            }
            break;

        case Key::Home: m_caret = 0;             break;
        case Key::End:  m_caret = m_text.size(); break;

        default: break;
    }
}

std::size_t TextField::previous_word_start() const
{
    std::size_t index = m_caret;

    while (index > 0 && m_text[index - 1] == U' ')
    {
        --index;
    }

    while (index > 0 && m_text[index - 1] != U' ')
    {
        --index;
    }

    return index;
}

std::size_t TextField::next_word_end() const
{
    std::size_t index = m_caret;

    while (index < m_text.size() && m_text[index] == U' ')
    {
        ++index;
    }

    while (index < m_text.size() && m_text[index] != U' ')
    {
        ++index;
    }

    return index;
}

float TextField::text_width(const std::size_t first, const std::size_t last) const
{
    return m_character_starts[last] - m_character_starts[first];
}

std::size_t TextField::caret_index_at(const float x) const
{
    // How far into the whole text it is, with the characters scrolled out of view.
    const float distance = x - text_position().x + m_character_starts[m_first_visible];

    for (std::size_t index = m_first_visible; index < m_text.size(); ++index)
    {
        // Before the middle of the character goes before it.
        if (distance < std::midpoint(m_character_starts[index], m_character_starts[index + 1]))
        {
            return index;
        }
    }

    return m_text.size();
}

void TextField::scroll()
{
    // Even with no room for text, as deleting some can leave the first visible character past its end.
    m_first_visible = std::min(m_first_visible, m_caret);

    // Before the field is arranged it has no width, and every character would be scrolled past.
    if (text_space() <= 0.0f)
    {
        return;
    }

    // Without the keyboard there is no caret to follow, so the text shows from its start.
    if (!m_focused)
    {
        m_first_visible = 0;
        return;
    }

    // The caret is drawn after the last character, so it needs its width too.
    while (m_first_visible < m_caret && text_width(m_first_visible, m_caret) + m_style.caret_width > text_space())
    {
        ++m_first_visible;
    }

    // Show earlier characters again while everything after them fits, such as after deleting.
    while (m_first_visible > 0 && text_width(m_first_visible - 1, m_text.size()) + m_style.caret_width <= text_space())
    {
        --m_first_visible;
    }
}

core::vec2 TextField::text_position() const
{
    // The line centred in the field, on whole pixels so the glyphs stay sharp.
    return
    {
        std::round(position().x + m_style.padding.x),
        std::round(position().y + (size().y - m_style.font->line_height()) / 2.0f)
    };
}

float TextField::text_space() const
{
    return size().x - 2.0f * m_style.padding.x;
}

void TextField::show_caret()
{
    m_since_caret_moved = { };
}

void TextField::lay_out_visible_text()
{
    if (!m_text_changed && m_first_visible == m_laid_out_first && text_space() == m_laid_out_space)
    {
        return;
    }

    m_text_changed   = false;
    m_laid_out_first = m_first_visible;
    m_laid_out_space = text_space();

    auto last_visible = m_first_visible;

    while (last_visible < m_text.size() && text_width(m_first_visible, last_visible + 1) <= text_space())
    {
        ++last_visible;
    }

    const auto visible = std::u32string_view { m_text }.substr(m_first_visible, last_visible - m_first_visible);

    // Only lays it out again if it differs.
    m_visible_text.set_text(core::utf8::encode(visible));
}

void TextField::keep_text()
{
    m_settings.text = core::utf8::encode(m_text);

    m_character_starts.resize(m_text.size() + 1);
    m_character_starts[0] = 0.0f;

    // The font's advances are in its atlas's pixels. In interface pixels they are the same at every interface scale,
    // so the text needs no measuring again when it changes.
    const auto to_interface = 1.0f / m_style.font->interface_scale();

    for (std::size_t index = 0; index < m_text.size(); ++index)
    {
        m_character_starts[index + 1] = m_character_starts[index] + m_style.font->glyph_for(m_text[index]).advance * to_interface;
    }
}

const FontAtlas& TextField::font_of(const style& style)
{
    if (style.font == nullptr)
    {
        throw std::runtime_error("A text field needs a font");
    }

    return *style.font;
}
