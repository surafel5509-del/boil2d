#include <game/States.hpp>

namespace game
{

using namespace boil2d;

PauseState::PauseState(StateStack& stack, Context& context)
: State(stack, context)
{
    m_theme = makeTheme(context);

    const float w = static_cast<float>(context.window->getSize().x);
    const float h = static_cast<float>(context.window->getSize().y);

    const float panelW = 360.f, panelH = 330.f;
    m_panel.position = Vec2((w - panelW) / 2.f, (h - panelH) / 2.f);
    m_panel.size = Vec2(panelW, panelH);

    m_title.setText("PAUSED");
    m_title.setAlign("center");
    m_title.setCharSize(52);
    m_title.position = Vec2(w / 2.f, m_panel.position.y + 20.f);

    m_menu.setItemSize(Vec2(280.f, 52.f));
    m_menu.setPosition(Vec2((w - 280.f) / 2.f, m_panel.position.y + 110.f));

    m_menu.addItem("RESUME", [this] { this->stack().pop(); });
    m_menu.addItem("SETTINGS", [this] { this->stack().push(StateSettings); });
    m_menu.addItem("QUIT TO TITLE", [this]
    {
       this->stack().clear();
       this->stack().push(StateTitle);
    });
}

bool PauseState::handleEvent(const sf::Event& event)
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
        if (event.key.code == sf::Keyboard::Escape ||
            event.key.code == sf::Keyboard::P)
        {
           this->stack().pop();
            return true;
        }
    }
    return false;
}

bool PauseState::update(float dt)
{
    // resume via the same action that paused
    if (this->context().input->pressed("pause"))
    {
       this->stack().pop();
        return false;
    }

    m_menu.update(dt, *this->context().input);
    return false; // freeze the game below
}

void PauseState::render(double alpha)
{
    (void)alpha;
    sf::RenderTarget& target = *this->context().window;

    // dim overlay
    const sf::Vector2f viewSize(target.getView().getSize());
    const sf::Vector2f viewCenter(target.getView().getCenter());
    sf::RectangleShape dim(viewSize * 2.f);
    dim.setPosition(viewCenter.x - viewSize.x, viewCenter.y - viewSize.y);
    dim.setFillColor(sf::Color(6, 8, 16, 170));
    target.draw(dim);

    m_panel.draw(target, m_theme);
    m_title.draw(target, m_theme);
    m_menu.draw(target, m_theme);
}

} // namespace game
