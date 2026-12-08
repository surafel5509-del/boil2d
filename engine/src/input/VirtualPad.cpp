#include <boil2d/input/VirtualPad.hpp>
#include <boil2d/core/Config.hpp>
#include <boil2d/resources/Resources.hpp>

#include <SFML/Graphics/CircleShape.hpp>
#include <algorithm>
#include <cmath>

namespace boil2d
{

namespace
{
VirtualButton virtualFromName(const std::string& name)
{
    if (name == "A") return VirtualButton::A;
    if (name == "B") return VirtualButton::B;
    if (name == "X") return VirtualButton::X;
    if (name == "Y") return VirtualButton::Y;
    return VirtualButton::None;
}
} // namespace

void VirtualPad::configure(const Config& config, Resources& resources)
{
    m_enabled = config.getBool("input/virtual_pad/enabled", true);
    m_mouseEmulation = config.getBool("input/virtual_pad/mouse_emulation", true);
    m_stickRadius = config.getFloat("input/virtual_pad/stick/radius", 88.f);
    m_deadZone = config.getFloat("input/virtual_pad/stick/dead_zone", 0.18f);
    setFont(resources.font(config.getString("input/virtual_pad/font", "fonts/minecraftia_8.ttf")));

    m_buttons.clear();
    const Json::Value buttons = config.section("input/virtual_pad/buttons");
    if (buttons.isArray())
    {
        for (Json::ArrayIndex i = 0; i < buttons.size(); ++i)
        {
            const Json::Value& b = buttons[i];
            addButton(b.get("action", "A").asString(),
                      b.get("label", "A").asString(),
                      virtualFromName(b.get("id", "A").asString()),
                      Vec2(b.get("x", 0.85f).asFloat(), b.get("y", 0.8f).asFloat()),
                      b.get("radius", 42.f).asFloat());
        }
    }
    else
    {
        // Sensible default layout: two action buttons bottom-right.
        addButton("jump", "A", VirtualButton::A, Vec2(0.88f, 0.78f), 48.f);
        addButton("fire", "B", VirtualButton::B, Vec2(0.76f, 0.86f), 42.f);
    }
}

void VirtualPad::addButton(const std::string& action, const std::string& label,
                           VirtualButton id, Vec2 anchor, float radius)
{
    Button b;
    b.action = action;
    b.label = label;
    b.id = id;
    b.anchor = anchor;
    b.radius = radius;
    m_buttons.push_back(b);
}

Vec2 VirtualPad::toPixels(const Vec2& anchor, const sf::RenderTarget& target) const
{
    const sf::Vector2u size = target.getSize();
    return Vec2(anchor.x * static_cast<float>(size.x), anchor.y * static_cast<float>(size.y));
}

void VirtualPad::handleEvent(const sf::Event& event, const sf::RenderWindow& window)
{
    if (!m_enabled) return;

    auto beginTouch = [&](unsigned int finger, Vec2 pos, bool fromMouse)
    {
        TouchPoint tp;
        tp.finger = finger;
        tp.position = pos;
        tp.origin = pos;
        tp.fromMouse = fromMouse;

        // Left 42% of the screen = stick zone.
        const sf::Vector2u size = window.getSize();
        const bool stickZone = pos.x < static_cast<float>(size.x) * 0.42f;

        if (stickZone && !m_stickActive)
        {
            tp.onStick = true;
            m_stickActive = true;
            m_stickOrigin = pos;
            m_stickPosition = pos;
        }
        else
        {
            for (std::size_t i = 0; i < m_buttons.size(); ++i)
            {
                const Vec2 bp = toPixels(m_buttons[i].anchor, window);
                if (length(pos - bp) <= m_buttons[i].radius * 1.35f)
                {
                    tp.buttonIndex = static_cast<int>(i);
                    m_buttons[i].down = true;
                    break;
                }
            }
        }
        m_touches.push_back(tp);
    };

    auto moveTouch = [&](unsigned int finger, Vec2 pos)
    {
        for (TouchPoint& tp : m_touches)
        {
            if (tp.finger != finger) continue;
            tp.position = pos;
            if (tp.onStick) m_stickPosition = pos;
            break;
        }
    };

    auto endTouch = [&](unsigned int finger)
    {
        for (std::size_t i = 0; i < m_touches.size(); ++i)
        {
            if (m_touches[i].finger != finger) continue;
            if (m_touches[i].onStick) m_stickActive = false;
            if (m_touches[i].buttonIndex >= 0)
                m_buttons[static_cast<std::size_t>(m_touches[i].buttonIndex)].down = false;
            m_touches.erase(m_touches.begin() + static_cast<long>(i));
            break;
        }
    };

    switch (event.type)
    {
        case sf::Event::TouchBegan:
            beginTouch(event.touch.finger,
                       Vec2(static_cast<float>(event.touch.x), static_cast<float>(event.touch.y)),
                       false);
            break;
        case sf::Event::TouchMoved:
            moveTouch(event.touch.finger,
                      Vec2(static_cast<float>(event.touch.x), static_cast<float>(event.touch.y)));
            break;
        case sf::Event::TouchEnded:
            endTouch(event.touch.finger);
            break;

        case sf::Event::MouseButtonPressed:
            if (m_mouseEmulation)
                beginTouch(9999,
                           Vec2(static_cast<float>(event.mouseButton.x),
                                static_cast<float>(event.mouseButton.y)),
                           true);
            break;
        case sf::Event::MouseMoved:
            if (m_mouseEmulation)
                moveTouch(9999, Vec2(static_cast<float>(event.mouseMove.x),
                                     static_cast<float>(event.mouseMove.y)));
            break;
        case sf::Event::MouseButtonReleased:
            if (m_mouseEmulation) endTouch(9999);
            break;

        default:
            break;
    }
}

Vec2 VirtualPad::stick() const
{
    if (!m_stickActive) return Vec2(0.f, 0.f);
    Vec2 d = m_stickPosition - m_stickOrigin;
    float len = length(d);
    if (len < 1e-4f) return Vec2(0.f, 0.f);

    float magnitude = clamp(len / m_stickRadius, 0.f, 1.f);
    if (magnitude < m_deadZone) return Vec2(0.f, 0.f);

    // Rescale so motion is continuous past the dead zone.
    magnitude = (magnitude - m_deadZone) / (1.f - m_deadZone);
    return normalized(d) * magnitude;
}

bool VirtualPad::buttonDown(VirtualButton id) const
{
    // Stick directions map to digital input as well.
    if (id == VirtualButton::StickLeft || id == VirtualButton::StickRight ||
        id == VirtualButton::StickUp || id == VirtualButton::StickDown)
    {
        const Vec2 s = stick();
        switch (id)
        {
            case VirtualButton::StickLeft:  return s.x < -0.35f;
            case VirtualButton::StickRight: return s.x > 0.35f;
            case VirtualButton::StickUp:    return s.y < -0.35f;
            case VirtualButton::StickDown:  return s.y > 0.35f;
            default: break;
        }
    }

    for (const Button& b : m_buttons)
        if (b.id == id && b.down) return true;
    return false;
}

bool VirtualPad::actionDown(const std::string& action) const
{
    for (const Button& b : m_buttons)
        if (b.action == action && b.down) return true;
    return false;
}

void VirtualPad::update()
{
    if (!m_stickActive) m_stickPosition = m_stickOrigin;
}

void VirtualPad::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
    if (!m_enabled) return;

    // --- floating stick
    if (m_stickActive)
    {
        sf::CircleShape outer(m_stickRadius);
        outer.setOrigin(m_stickRadius, m_stickRadius);
        outer.setPosition(m_stickOrigin);
        outer.setFillColor(sf::Color(255, 255, 255, 26));
        outer.setOutlineColor(sf::Color(255, 255, 255, 70));
        outer.setOutlineThickness(2.f);
        target.draw(outer, states);

        Vec2 knobPos = m_stickPosition;
        const Vec2 d = m_stickPosition - m_stickOrigin;
        const float len = length(d);
        if (len > m_stickRadius) knobPos = m_stickOrigin + normalized(d) * m_stickRadius;

        sf::CircleShape knob(m_stickRadius * 0.42f);
        knob.setOrigin(m_stickRadius * 0.42f, m_stickRadius * 0.42f);
        knob.setPosition(knobPos);
        knob.setFillColor(sf::Color(255, 255, 255, 70));
        target.draw(knob, states);
    }
    else
    {
        // Hint circle so players discover the stick zone.
        const sf::Vector2u size = target.getSize();
        sf::CircleShape hint(m_stickRadius * 0.9f);
        hint.setOrigin(m_stickRadius * 0.9f, m_stickRadius * 0.9f);
        hint.setPosition(static_cast<float>(size.x) * 0.16f, static_cast<float>(size.y) * 0.72f);
        hint.setFillColor(sf::Color(255, 255, 255, 12));
        hint.setOutlineColor(sf::Color(255, 255, 255, 26));
        hint.setOutlineThickness(2.f);
        target.draw(hint, states);
    }

    // --- buttons
    for (const Button& b : m_buttons)
    {
        const Vec2 pos = toPixels(b.anchor, target);

        sf::CircleShape circle(b.radius);
        circle.setOrigin(b.radius, b.radius);
        circle.setPosition(pos);
        circle.setFillColor(b.down ? sf::Color(255, 255, 255, 90) : sf::Color(255, 255, 255, 34));
        circle.setOutlineColor(sf::Color(255, 255, 255, 80));
        circle.setOutlineThickness(2.f);
        target.draw(circle, states);

        sf::Text label = m_text;
        label.setString(b.label);
        label.setCharacterSize(static_cast<unsigned int>(b.radius * 0.62f));
        label.setFillColor(sf::Color(255, 255, 255, 190));
        const sf::FloatRect bounds = label.getLocalBounds();
        label.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
        label.setPosition(pos);
        target.draw(label, states);
    }
}

} // namespace boil2d
