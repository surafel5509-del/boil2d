////////////////////////////////////////////////////////////
// boil2d demo — shared UI helpers (theme + starfield)
////////////////////////////////////////////////////////////
#include <game/States.hpp>

namespace game
{

using namespace boil2d;

ui::Theme makeTheme(Context& context)
{
    ui::Theme theme;
    theme.font = &context.resources->font(
        context.config->getString("game/ui_font", "fonts/LeagueGothic-Regular.otf"));
    theme.charSize = 26;
    return theme;
}

bool pointerFromEvent(const sf::Event& event, Vec2& pos, bool& pressed, bool& released)
{
    pressed = released = false;
    switch (event.type)
    {
        case sf::Event::MouseButtonPressed:
            pos = Vec2(static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y));
            pressed = true;
            return true;
        case sf::Event::MouseButtonReleased:
            pos = Vec2(static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y));
            released = true;
            return true;
        case sf::Event::MouseMoved:
            pos = Vec2(static_cast<float>(event.mouseMove.x), static_cast<float>(event.mouseMove.y));
            return true;
        case sf::Event::TouchBegan:
            pos = Vec2(static_cast<float>(event.touch.x), static_cast<float>(event.touch.y));
            pressed = true;
            return true;
        case sf::Event::TouchEnded:
            pos = Vec2(static_cast<float>(event.touch.x), static_cast<float>(event.touch.y));
            released = true;
            return true;
        case sf::Event::TouchMoved:
            pos = Vec2(static_cast<float>(event.touch.x), static_cast<float>(event.touch.y));
            return true;
        default:
            return false;
    }
}

// ------------------------------------------------------------------ starfield
void Starfield::generate(Vec2 area, int count)
{
    m_area = area;
    m_stars.clear();
    for (int i = 0; i < count; ++i)
    {
        Star s;
        s.position = Vec2(rng().range(0.f, area.x), rng().range(0.f, area.y));
        s.depth = rng().range(0.15f, 1.f);
        s.size = rng().range(1.f, 2.6f);
        s.twinkle = rng().range(0.f, 6.28f);
        m_stars.push_back(s);
    }
}

void Starfield::update(float dt, float scrollSpeed)
{
    m_time += dt;
    for (Star& s : m_stars)
    {
        s.position.x -= scrollSpeed * s.depth * dt;
        if (s.position.x < -4.f) s.position.x += m_area.x + 8.f;
    }
}

void Starfield::draw(sf::RenderTarget& target, Vec2 origin) const
{
    for (const Star& s : m_stars)
    {
        const float tw = 0.55f + 0.45f * std::sin(m_time * (1.4f + s.depth) + s.twinkle);
        const sf::Uint8 a = static_cast<sf::Uint8>(90.f + 150.f * tw * s.depth);
        sf::RectangleShape star(Vec2(s.size, s.size));
        star.setPosition(origin.x + s.position.x, origin.y + s.position.y);
        star.setFillColor(sf::Color(210, 225, 255, a));
        target.draw(star);
    }
}

} // namespace game
