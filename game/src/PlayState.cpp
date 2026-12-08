#include <game/States.hpp>
#include <game/Level.hpp>
#include <game/Gameplay.hpp>

#include <boil2d/core/Engine.hpp>

#include <cmath>

namespace game
{

using namespace boil2d;

PlayState::PlayState(StateStack& stack, Context& context, DataPtr data)
: State(stack, context), m_data(std::move(data))
{
    m_theme = makeTheme(context);

    // ---------------------------------------------------------- world
    m_scene = std::make_unique<Scene>(context);
    const LevelInfo level = buildLevel(*m_scene, m_data->levelPath, *m_data);

    m_camera.init(*context.window);
    if (level.loaded) m_camera.setBounds(level.bounds);
    m_camera.setCenter(level.playerSpawn);
    m_cameraTarget = level.playerSpawn;

    m_stars.generate(Vec2(1600.f, 900.f), 190);

    // wire player / goal events
    if (Entity* player = m_scene->find("player"))
    {
        m_player = player->get<PlayerBehavior>();
        if (m_player)
        {
            m_player->onRespawn = [this]
            {
                m_camera.addTrauma(0.55f);
                m_transition.flash(sf::Color(255, 80, 80, 120), 0.35f);
            };
            m_player->onDeath = [this]
            {
                m_pendingGameOver = true;
                m_camera.addTrauma(0.9f);
            };
        }
    }
    m_scene->forEach("goal", [this](Entity& goal)
    {
        if (auto* g = goal.get<GoalBehavior>())
        {
            g->onReached = [this]
            {
                if (m_pendingVictory || m_pendingGameOver) return;
                m_pendingVictory = true;
                m_data->victory = true;
                m_data->score += 250;
               this->context().audio->playSound("sfx/win", 95.f);
            };
        }
    });

    m_scene->physics().setDebugDraw(m_debugDraw);
    m_debugDraw.setShowShapes(true);

    setupHud();
}

PlayState::~PlayState() = default;

void PlayState::setupHud()
{
    m_scoreLabel.setCharSize(28);
    m_scoreLabel.position = Vec2(18.f, 10.f);
    m_scoreLabel.setColor(sf::Color(235, 240, 255));

    m_coinsLabel.setCharSize(28);
    m_coinsLabel.position = Vec2(18.f, 44.f);
    m_coinsLabel.setColor(sf::Color(255, 210, 110));

    m_livesLabel.setCharSize(28);
    m_livesLabel.position = Vec2(18.f, 78.f);
    m_livesLabel.setColor(sf::Color(255, 130, 130));

    m_hintLabel.setCharSize(24);
    m_hintLabel.setAlign("center");
    m_hintLabel.setColor(sf::Color(200, 210, 255, 210));
    const float w = static_cast<float>(this->context().window->getSize().x);
    const float h = static_cast<float>(this->context().window->getSize().y);
    m_hintLabel.position = Vec2(w / 2.f, h - 64.f);

    m_progress.position = Vec2(18.f, 112.f);
    m_progress.size = Vec2(220.f, 12.f);
}

void PlayState::updateHud()
{
    m_scoreLabel.setText("SCORE " + std::to_string(m_data->score));
    m_coinsLabel.setText("COINS " + std::to_string(m_data->coins));
    m_livesLabel.setText("LIVES " + std::to_string(std::max(0, m_data->lives)));

    if (m_scene && m_scene->tileMap())
    {
        const float maxX = std::max(1.f, m_scene->tileMap()->pixelSize().x);
        m_progress.setValue(m_camera.center().x / maxX);
    }
}

bool PlayState::handleEvent(const sf::Event& event)
{
    if (event.type == sf::Event::KeyPressed)
    {
        if (event.key.code == sf::Keyboard::Escape ||
            event.key.code == sf::Keyboard::P)
        {
           this->stack().push(StatePause);
            return true;
        }
        if (event.key.code == sf::Keyboard::F3)
        {
            m_debugPhysics = !m_debugPhysics;
            return true;
        }
    }
    return false;
}

bool PlayState::update(float dt)
{
    if (this->context().input->pressed("pause"))
    {
       this->stack().push(StatePause);
        return false;
    }

    // gestures: swipe detection is available via this->context().gestures()
    m_scene->update(dt);

    // camera follow
    if (m_player && m_player->owner)
    {
        if (Transform* t = m_player->owner->get<Transform>())
            m_cameraTarget = t->position + Vec2(0.f, -24.f);
    }
    m_camera.follow(m_cameraTarget, 0.22f, dt);

    m_stars.update(dt, 34.f);
    m_transition.update(dt);
    updateHud();

    if (m_introTimer > 0.f) m_introTimer -= dt;

    // end-of-level transitions
    if ((m_pendingGameOver || m_pendingVictory) && !m_transition.active())
    {
        m_transition.start(TransitionType::Fade, 0.45f, [this]
        {
           this->stack().replace(StateGameOver);
        });
    }
    return true;
}

void PlayState::render(double alpha)
{
    sf::RenderTarget& target = *this->context().window;

    // ---------------- world pass
    m_camera.apply(*this->context().window, alpha);

    const Vec2 viewSize = m_camera.visibleSize();
    m_stars.draw(target, m_camera.center() - viewSize * 0.5f);

    m_scene->setRenderOrigin(m_camera.center());
    m_scene->render(target, alpha);

    if (m_debugPhysics)
        m_scene->physics().drawDebug(target);

    // ---------------- screen-space HUD
    target.setView(*this->context().guiView);

    m_scoreLabel.draw(target, m_theme);
    m_coinsLabel.draw(target, m_theme);
    m_livesLabel.draw(target, m_theme);
    m_progress.draw(target, m_theme);

    if (m_introTimer > 0.f)
    {
        m_hintLabel.setText(platform::isAndroid()
            ? "left side: virtual stick   buttons: jump / attack"
            : "A / D move    SPACE jump    ESC pause    F3 physics debug");
        m_hintLabel.draw(target, m_theme);
    }

    m_transition.draw(target);
}

void PlayState::onPause()
{
    // Engine pauses the loop automatically on focus loss (mobile: app backgrounded).
}

void PlayState::onResume()
{
}

} // namespace game
