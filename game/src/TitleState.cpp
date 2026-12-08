#include <game/States.hpp>

#include <boil2d/core/Engine.hpp>

#include <cmath>

namespace game
{

using namespace boil2d;

TitleState::TitleState(StateStack& stack, Context& context, DataPtr data)
: State(stack, context), m_data(std::move(data))
{
    m_theme = makeTheme(context);
    m_stars.generate(Vec2(1280.f, 720.f), 150);

    const float w = static_cast<float>(context.window->getSize().x);

    m_menu.setItemSize(Vec2(300.f, 56.f));
    m_menu.setPosition(Vec2(w * 0.5f - 150.f, 300.f));
    m_menu.addItem("START GAME", [this] { startGame(); });
    m_menu.addItem("SETTINGS", [this] { this->stack().push(StateSettings); });

#ifdef SFML_SYSTEM_ANDROID
    // On mobile the OS owns the app lifecycle; no quit entry.
#else
    m_menu.addItem("QUIT", [this] {this->context().window->close(); });
#endif
}

void TitleState::startGame()
{
    if (m_transition.active()) return;

    m_data->score = 0;
    m_data->coins = 0;
    m_data->lives = 3;
    m_data->victory = false;

    m_transition.start(TransitionType::Fade, 0.35f, [this]
    {
       this->stack().replace(StatePlay);
    });
}

bool TitleState::handleEvent(const sf::Event& event)
{
    Vec2 pos;
    bool pressed = false, released = false;
    if (pointerFromEvent(event, pos, pressed, released))
    {
        m_menu.onPointer(pos, pressed, released, !released);
        return true;
    }

    if (event.type == sf::Event::KeyPressed)
    {
        if (event.key.code == sf::Keyboard::Escape)
        {
           this->context().window->close();
            return true;
        }
    }
    return false;
}

bool TitleState::update(float dt)
{
    m_transition.update(dt);
    m_stars.update(dt, 26.f);
    m_titleBob += dt;

    m_menu.update(dt, *this->context().input);
    return false;
}

void TitleState::render(double alpha)
{
    (void)alpha;
    sf::RenderTarget& target = *this->context().window;

    // sky gradient
    const sf::Vector2f viewSize(target.getView().getSize());
    const sf::Vector2f viewCenter(target.getView().getCenter());
    sf::RectangleShape sky(viewSize * 2.f);
    sky.setPosition(viewCenter.x - viewSize.x, viewCenter.y - viewSize.y);
    sky.setFillColor(sf::Color(16, 18, 38));
    target.draw(sky);

    m_stars.draw(target, Vec2(viewCenter.x - viewSize.x, viewCenter.y - viewSize.y));

    // title
    sf::Text title;
    title.setFont(*m_theme.font);
    title.setString("NEON HOP");
    title.setCharacterSize(110);
    title.setFillColor(sf::Color(120, 220, 255));
    sf::FloatRect tb = title.getLocalBounds();
    title.setOrigin(tb.left + tb.width / 2.f, tb.top + tb.height / 2.f);
    const float bob = std::sin(m_titleBob * 1.6f) * 8.f;
    title.setPosition(viewCenter.x, 170.f + bob);
    target.draw(title);

    sf::Text subtitle;
    subtitle.setFont(*m_theme.font);
    subtitle.setString("a boil2d engine demo");
    subtitle.setCharacterSize(30);
    subtitle.setFillColor(sf::Color(150, 160, 200));
    sf::FloatRect sb = subtitle.getLocalBounds();
    subtitle.setOrigin(sb.left + sb.width / 2.f, sb.top + sb.height / 2.f);
    subtitle.setPosition(viewCenter.x, 245.f + bob * 0.6f);
    target.draw(subtitle);

    m_menu.draw(target, m_theme);
    m_transition.draw(target);
}

} // namespace game
