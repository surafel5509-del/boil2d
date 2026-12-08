#include <game/States.hpp>

#include <cmath>

namespace game
{

using namespace boil2d;

GameOverState::GameOverState(StateStack& stack, Context& context, DataPtr data)
: State(stack, context), m_data(std::move(data))
{
    m_theme = makeTheme(context);
    m_stars.generate(Vec2(1280.f, 720.f), 150);

    const float w = static_cast<float>(context.window->getSize().x);

    m_headline.setText(m_data->victory ? "LEVEL COMPLETE!" : "GAME OVER");
    m_headline.setAlign("center");
    m_headline.setCharSize(84);
    m_headline.setColor(m_data->victory ? sf::Color(140, 255, 180) : sf::Color(255, 120, 120));
    m_headline.position = Vec2(w / 2.f, 150.f);

    m_summary.setText("SCORE " + std::to_string(m_data->score) +
                      "     COINS " + std::to_string(m_data->coins));
    m_summary.setAlign("center");
    m_summary.setCharSize(34);
    m_summary.setColor(sf::Color(210, 215, 240));
    m_summary.position = Vec2(w / 2.f, 250.f);

    m_menu.setItemSize(Vec2(300.f, 56.f));
    m_menu.setPosition(Vec2(w * 0.5f - 150.f, 330.f));
    m_menu.addItem("PLAY AGAIN", [this]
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
    });
    m_menu.addItem("MAIN MENU", [this]
    {
        if (m_transition.active()) return;
        m_transition.start(TransitionType::Fade, 0.35f, [this]
        {
           this->stack().replace(StateTitle);
        });
    });
}

bool GameOverState::handleEvent(const sf::Event& event)
{
    Vec2 pos;
    bool pressed = false, released = false;
    if (pointerFromEvent(event, pos, pressed, released))
    {
        m_menu.onPointer(pos, pressed, released, !released);
        return true;
    }
    return false;
}

bool GameOverState::update(float dt)
{
    m_transition.update(dt);
    m_stars.update(dt, 22.f);
    m_bob += dt;
    m_menu.update(dt, *this->context().input);
    return false;
}

void GameOverState::render(double alpha)
{
    (void)alpha;
    sf::RenderTarget& target = *this->context().window;

    const sf::Vector2f viewSize(target.getView().getSize());
    const sf::Vector2f viewCenter(target.getView().getCenter());

    sf::RectangleShape sky(viewSize * 2.f);
    sky.setPosition(viewCenter.x - viewSize.x, viewCenter.y - viewSize.y);
    sky.setFillColor(sf::Color(14, 15, 30));
    target.draw(sky);

    m_stars.draw(target, Vec2(viewCenter.x - viewSize.x, viewCenter.y - viewSize.y));

    m_headline.position.y = 150.f + std::sin(m_bob * 1.4f) * 6.f;
    m_headline.draw(target, m_theme);
    m_summary.draw(target, m_theme);
    m_menu.draw(target, m_theme);
    m_transition.draw(target);
}

} // namespace game
