#include "text_field.hpp"

#include "utf8.hpp"

TextField::TextField(const settings& settings, const style& style)
    : m_settings(settings)
    , m_style(style)
    , m_visible_text(font_of(style))
    , m_placeholder(font_of(style), settings.placeholder)
{
    if (style.atlas == nullptr || style.normal == nullptr || style.focused == nullptr || style.caret == nullptr)
    {
        throw std::runtime_error("A text field needs an atlas and its sprites");
    }

    set_text(settings.text);
}

math::vec2 TextField::preferred_size() const
{
    return
    {
        m_settings.minimum_size.x,
        std::max(m_settings.minimum_size.y, std::ceil(m_style.font->line_height()) + 2.0f * m_style.padding.y)
    };
}

void TextField::update(const platform::WindowInput& input)
{
    m_submitted = false;
    m_changed   = false;

    // A mouse button held down since before the mouse came over the field is dragging something else.
    const bool mouse_free = !input.any_mouse_button_down() || input.was_mouse_button_pressed(platform::MouseButton::Left);

    const std::optional<math::vec2> mouse = mouse_position(input);

    m_hovered = mouse_free && mouse && contains(*mouse);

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

    scroll_to_caret();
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

void TextField::draw_sprites(const SpriteRenderer& renderer) const
{
    renderer.draw_sliced(*m_style.atlas, m_focused ? *m_style.focused : *m_style.normal, position(), size(), m_style.border);

    // On for one blink period, then off for one.
    const float since_moved = std::chrono::duration<float> { std::chrono::steady_clock::now() - m_caret_moved }.count();
    const bool  caret_shown = std::fmod(since_moved, 2.0f * m_style.caret_blink.count()) < m_style.caret_blink.count();

    if (m_focused && caret_shown)
    {
        const math::vec2 text_corner = text_position();

        // A little shorter than the line, about as tall as capitals and descenders.
        const float caret_inset = std::round(m_style.font->line_height() / 8.0f);

        const math::vec2 caret_corner { std::round(text_corner.x + text_width(m_first_visible, m_caret)), text_corner.y + caret_inset };

        renderer.draw_sliced(*m_style.atlas, *m_style.caret, caret_corner, { m_style.caret_width, std::round(m_style.font->line_height()) - 2.0f * caret_inset }, 0.0f);
    }
}

void TextField::draw_text(TextRenderer& renderer) const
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

std::string TextField::text() const
{
    return Utf8::encode(m_text);
}

void TextField::set_text(const std::string_view text)
{
    m_text = Utf8::decode(text);

    if (m_text.size() > m_settings.maximum_length)
    {
        m_text.resize(m_settings.maximum_length);
    }

    m_caret         = m_text.size();
    m_first_visible = 0;
    m_text_changed  = true;

    scroll_to_caret();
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

    for (const char32_t character : input.typed_text())
    {
        if (m_text.size() < m_settings.maximum_length)
        {
            m_text.insert(m_caret, 1, character);
            ++m_caret;
            m_changed = true;
        }
    }

    if (input.was_key_typed(Key::Backspace) && m_caret > 0)
    {
        m_text.erase(m_caret - 1, 1);
        --m_caret;
        m_changed = true;
    }

    if (input.was_key_typed(Key::Delete) && m_caret < m_text.size())
    {
        m_text.erase(m_caret, 1);
        m_changed = true;
    }

    const bool by_word = input.is_key_down(Key::Control);

    if (input.was_key_typed(Key::Left) && m_caret > 0)
    {
        m_caret = by_word ? previous_word_start() : m_caret - 1;
    }

    if (input.was_key_typed(Key::Right) && m_caret < m_text.size())
    {
        m_caret = by_word ? next_word_end() : m_caret + 1;
    }

    if (input.was_key_typed(Key::Home))
    {
        m_caret = 0;
    }

    if (input.was_key_typed(Key::End))
    {
        m_caret = m_text.size();
    }

    if (m_changed || m_caret != caret_before)
    {
        show_caret();
    }

    m_text_changed = m_text_changed || m_changed;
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
    float width = 0.0f;

    for (std::size_t index = first; index < last; ++index)
    {
        width += m_style.font->glyph_for(m_text[index]).advance;
    }

    return width;
}

std::size_t TextField::caret_index_at(const float x) const
{
    float left = text_position().x;

    for (std::size_t index = m_first_visible; index < m_text.size(); ++index)
    {
        const float advance = m_style.font->glyph_for(m_text[index]).advance;

        // Before the middle of the character goes before it.
        if (x < left + advance / 2.0f)
        {
            return index;
        }

        left += advance;
    }

    return m_text.size();
}

void TextField::scroll_to_caret()
{
    if (m_caret < m_first_visible)
    {
        m_first_visible = m_caret;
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

math::vec2 TextField::text_position() const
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
    m_caret_moved = std::chrono::steady_clock::now();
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

    std::size_t last_visible = m_first_visible;

    while (last_visible < m_text.size() && text_width(m_first_visible, last_visible + 1) <= text_space())
    {
        ++last_visible;
    }

    const std::u32string_view visible = std::u32string_view { m_text }.substr(m_first_visible, last_visible - m_first_visible);

    // Only lays it out again if it differs.
    m_visible_text.set_text(Utf8::encode(visible));
}

const FontAtlas& TextField::font_of(const style& style)
{
    if (style.font == nullptr)
    {
        throw std::runtime_error("A text field needs a font");
    }

    return *style.font;
}
