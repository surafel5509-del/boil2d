#include <boil2d/ui/UI.hpp>
#include <boil2d/input/Input.hpp>

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>

#include <cmath>

namespace boil2d
{
namespace ui
{

// ------------------------------------------------------------------ helpers
namespace
{

void drawRect(sf::RenderTarget& target, const Rect& r, const sf::Color& fill,
              const sf::Color& outline, float outlineThickness)
{
    sf::RectangleShape shape(Vec2(std::max(1.f, r.width), std::max(1.f, r.height)));
    shape.setPosition(r.left, r.top);
    shape.setFillColor(fill);
    if (outlineThickness > 0.f)
    {
        shape.setOutlineColor(outline);
        shape.setOutlineThickness(outlineThickness);
    }
    target.draw(shape);
}

sf::Text makeText(const Theme& theme, const std::string& str, unsigned int charSize,
                  const sf::Color& color)
{
    sf::Text text;
    if (theme.font) text.setFont(*theme.font);
    text.setString(str);
    text.setCharacterSize(charSize ? charSize : theme.charSize);
    text.setFillColor(color);
    return text;
}

void drawTextCentered(sf::RenderTarget& target, const sf::Text& prototype,
                      const Vec2& center)
{
    sf::Text text = prototype;
    const sf::FloatRect b = text.getLocalBounds();
    text.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
    text.setPosition(center);
    target.draw(text);
}

} // namespace

// ------------------------------------------------------------------ widget
bool Widget::contains(const Vec2& p) const
{
    return pointInRect(p, bounds());
}

bool Widget::onPointer(const Vec2& pos, bool pressed, bool released, bool down)
{
    m_hovered = contains(pos) && down;
    if (pressed && contains(pos))
    {
        m_pressedHere = true;
        return true;
    }
    if (released && m_pressedHere)
    {
        m_pressedHere = false;
        return true;
    }
    return false;
}

// ------------------------------------------------------------------ label
void Label::draw(sf::RenderTarget& target, const Theme& theme) const
{
    const sf::Color color = m_hasColor ? m_color : theme.textColor;
    sf::Text text = makeText(theme, m_text, m_hasCharSize ? m_charSize : theme.charSize, color);

    float x = position.x;
    const sf::FloatRect b = text.getLocalBounds();
    if (m_align == "center") x -= b.width / 2.f;
    else if (m_align == "right") x -= b.width;

    text.setPosition(x, position.y);
    target.draw(text);
}

// ------------------------------------------------------------------ button
bool Button::onPointer(const Vec2& pos, bool pressed, bool released, bool down)
{
    m_hovered = contains(pos) && down;

    if (pressed && contains(pos))
    {
        m_pressedHere = true;
        return true;
    }
    if (released && m_pressedHere)
    {
        m_pressedHere = false;
        if (contains(pos) && m_onClick) m_onClick();
        return true;
    }
    return false;
}

void Button::draw(sf::RenderTarget& target, const Theme& theme) const
{
    const sf::Color fill = m_pressedHere ? theme.buttonPressed
                          : (m_hovered ? theme.buttonHover : theme.button);
    drawRect(target, bounds(), fill, theme.outline, theme.outlineThickness);

    sf::Text text = makeText(theme, m_label, theme.charSize, theme.textColor);
    drawTextCentered(target, text, position + size * 0.5f);
}

// ------------------------------------------------------------------ toggle
bool Toggle::onPointer(const Vec2& pos, bool pressed, bool released, bool down)
{
    m_hovered = contains(pos) && down;
    if (pressed && contains(pos))
    {
        m_pressedHere = true;
        return true;
    }
    if (released && m_pressedHere)
    {
        m_pressedHere = false;
        if (contains(pos))
        {
            m_value = !m_value;
            if (m_onChange) m_onChange(m_value);
        }
        return true;
    }
    return false;
}

void Toggle::draw(sf::RenderTarget& target, const Theme& theme) const
{
    const sf::Color fill = m_hovered ? theme.buttonHover : theme.button;
    drawRect(target, bounds(), fill, theme.outline, theme.outlineThickness);

    sf::Text text = makeText(theme, m_label, theme.charSize, theme.textColor);
    const sf::FloatRect b = text.getLocalBounds();
    text.setPosition(position.x + theme.padding, position.y + (size.y - b.height) / 2.f - b.top);
    target.draw(text);

    // checkbox
    const float boxSize = size.y - theme.padding * 2.f;
    Rect box(position.x + size.x - boxSize - theme.padding,
             position.y + (size.y - boxSize) / 2.f, boxSize, boxSize);
    drawRect(target, box, m_value ? theme.accent : theme.sliderTrack, theme.outline, 1.f);

    if (m_value)
    {
        sf::Text check = makeText(theme, "x", theme.charSize, sf::Color::White);
        drawTextCentered(target, check, Vec2(box.left + box.width / 2.f,
                                             box.top + box.height / 2.f));
    }
}

// ------------------------------------------------------------------ slider
bool Slider::onPointer(const Vec2& pos, bool pressed, bool released, bool down)
{
    m_hovered = contains(pos) && down;
    if (pressed && contains(pos))
    {
        m_pressedHere = true;
    }
    if (m_pressedHere && down)
    {
        const float trackLeft = position.x + 140.f;
        const float trackWidth = std::max(1.f, size.x - 156.f);
        m_value = clamp((pos.x - trackLeft) / trackWidth, 0.f, 1.f);
        if (m_onChange) m_onChange(m_value);
        return true;
    }
    if (released && m_pressedHere)
    {
        m_pressedHere = false;
        return true;
    }
    return false;
}

void Slider::draw(sf::RenderTarget& target, const Theme& theme) const
{
    sf::Text label = makeText(theme, m_label, theme.charSize, theme.textColor);
    const sf::FloatRect lb = label.getLocalBounds();
    label.setPosition(position.x + theme.padding, position.y + (size.y - lb.height) / 2.f - lb.top);
    target.draw(label);

    const float trackLeft = position.x + 140.f;
    const float trackWidth = std::max(1.f, size.x - 156.f);
    const float trackY = position.y + size.y / 2.f;

    drawRect(target, Rect(trackLeft, trackY - 3.f, trackWidth, 6.f),
             theme.sliderTrack, sf::Color::Transparent, 0.f);
    drawRect(target, Rect(trackLeft, trackY - 3.f, trackWidth * m_value, 6.f),
             theme.accent, sf::Color::Transparent, 0.f);

    // knob
    const float knobX = trackLeft + trackWidth * m_value;
    sf::RectangleShape knob(Vec2(12.f, 18.f));
    knob.setPosition(knobX - 6.f, trackY - 9.f);
    knob.setFillColor(m_hovered ? theme.accent : theme.textColor);
    target.draw(knob);

    char buf[16];
    std::snprintf(buf, sizeof(buf), "%d", static_cast<int>(std::round(m_value * m_displayScale)));
    sf::Text valueText = makeText(theme, buf, theme.charSize, theme.textColorDim);
    const sf::FloatRect vb = valueText.getLocalBounds();
    valueText.setPosition(position.x + size.x - vb.width - 4.f, position.y + (size.y - vb.height) / 2.f - vb.top);
    target.draw(valueText);
}

// ------------------------------------------------------------------ progress
void ProgressBar::draw(sf::RenderTarget& target, const Theme& theme) const
{
    drawRect(target, bounds(), theme.sliderTrack, theme.outline, 1.f);
    if (m_value > 0.001f)
        drawRect(target, Rect(position.x, position.y, size.x * m_value, size.y),
                 m_fill, sf::Color::Transparent, 0.f);
}

// ------------------------------------------------------------------ panel
void Panel::draw(sf::RenderTarget& target, const Theme& theme) const
{
    drawRect(target, bounds(), theme.panel, theme.outline, theme.outlineThickness);
}

// ------------------------------------------------------------------ menu
void Menu::addItem(const std::string& label, std::function<void()> action)
{
    m_items.push_back({label, std::move(action), true});
}

void Menu::setSelected(int index)
{
    if (m_items.empty()) { m_selected = 0; return; }
    m_selected = clamp(index, 0, static_cast<int>(m_items.size()) - 1);
}

Rect Menu::itemRect(int index) const
{
    return Rect(m_position.x,
                m_position.y + static_cast<float>(index) * (m_itemSize.y + m_spacing),
                m_itemSize.x, m_itemSize.y);
}

void Menu::update(float dt, InputManager& input)
{
    m_pulse += dt;

    if (m_items.empty()) return;

    if (input.pressed("up"))
    {
        int next = m_selected - 1;
        if (next < 0) next = m_wrap ? static_cast<int>(m_items.size()) - 1 : 0;
        m_selected = next;
    }
    if (input.pressed("down"))
    {
        int next = m_selected + 1;
        if (next >= static_cast<int>(m_items.size()))
            next = m_wrap ? 0 : static_cast<int>(m_items.size()) - 1;
        m_selected = next;
    }
    if (input.pressed("confirm") || input.pressed("fire"))
    {
        if (m_items[static_cast<std::size_t>(m_selected)].enabled &&
            m_items[static_cast<std::size_t>(m_selected)].action)
            m_items[static_cast<std::size_t>(m_selected)].action();
    }
}

bool Menu::onPointer(const Vec2& pos, bool pressed, bool released, bool down)
{
    (void)down;
    for (int i = 0; i < static_cast<int>(m_items.size()); ++i)
    {
        if (!itemRect(i).contains(pos)) continue;

        if (pressed)
        {
            m_selected = i;
            return true;
        }
        if (released && m_selected == i && itemRect(i).contains(pos))
        {
            if (m_items[static_cast<std::size_t>(i)].enabled &&
                m_items[static_cast<std::size_t>(i)].action)
                m_items[static_cast<std::size_t>(i)].action();
            return true;
        }
    }
    return false;
}

void Menu::draw(sf::RenderTarget& target, const Theme& theme) const
{
    for (int i = 0; i < static_cast<int>(m_items.size()); ++i)
    {
        const Item& item = m_items[static_cast<std::size_t>(i)];
        const Rect r = itemRect(i);
        const bool selected = (i == m_selected);

        sf::Color fill = selected ? theme.buttonHover : theme.button;
        if (!item.enabled) fill = sf::Color(30, 30, 38, 200);
        drawRect(target, r, fill, selected ? theme.accent : theme.outline,
                 selected ? 2.f : theme.outlineThickness);

        // subtle pulse on the selected row
        if (selected)
        {
            const float glow = 0.5f + 0.5f * std::sin(m_pulse * 4.f);
            sf::RectangleShape edge(Vec2(4.f, r.height));
            edge.setPosition(r.left, r.top);
            edge.setFillColor(sf::Color(theme.accent.r, theme.accent.g, theme.accent.b,
                                        static_cast<sf::Uint8>(120 + 100 * glow)));
            target.draw(edge);
        }

        sf::Text text = makeText(theme, item.label, theme.charSize,
                                 item.enabled ? theme.textColor : theme.textColorDim);
        drawTextCentered(target, text, Vec2(r.left + r.width / 2.f, r.top + r.height / 2.f));
    }
}

} // namespace ui
} // namespace boil2d
