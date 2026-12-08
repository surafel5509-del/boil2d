#include <game/States.hpp>

#include <boil2d/core/Engine.hpp>

namespace game
{

using namespace boil2d;

SettingsState::SettingsState(StateStack& stack, Context& context)
: State(stack, context)
{
    m_theme = makeTheme(context);

    const float w = static_cast<float>(context.window->getSize().x);
    const float h = static_cast<float>(context.window->getSize().y);

    const float panelW = 460.f, panelH = 420.f;
    m_panel.position = Vec2((w - panelW) / 2.f, (h - panelH) / 2.f);
    m_panel.size = Vec2(panelW, panelH);

    m_title.setText("SETTINGS");
    m_title.setAlign("center");
    m_title.setCharSize(44);
    m_title.position = Vec2(w / 2.f, m_panel.position.y + 18.f);

    const float x = m_panel.position.x + 40.f;
    float y = m_panel.position.y + 90.f;

    AudioManager& audio = *context.audio;

    m_master = ui::Slider("MASTER", audio.masterVolume() / 100.f,
                          [&audio](float v) { audio.setMasterVolume(v * 100.f); });
    m_master.setDisplayScale(100.f);
    m_master.position = Vec2(x, y);
    m_master.size = Vec2(panelW - 80.f, 48.f);
    y += 62.f;

    m_music = ui::Slider("MUSIC", audio.musicVolume() / 100.f,
                         [&audio](float v) { audio.setMusicVolume(v * 100.f); });
    m_music.setDisplayScale(100.f);
    m_music.position = Vec2(x, y);
    m_music.size = Vec2(panelW - 80.f, 48.f);
    y += 62.f;

    m_sfx = ui::Slider("SFX", audio.sfxVolume() / 100.f,
                       [&audio](float v) { audio.setSfxVolume(v * 100.f); });
    m_sfx.setDisplayScale(100.f);
    m_sfx.position = Vec2(x, y);
    m_sfx.size = Vec2(panelW - 80.f, 48.f);
    y += 62.f;

    m_mute = ui::Toggle("MUTE", audio.muted(),
                        [&audio](bool v) { audio.setMuted(v); });
    m_mute.position = Vec2(x, y);
    m_mute.size = Vec2(panelW - 80.f, 46.f);
    y += 58.f;

    Engine* engine = context.engine;
    m_fps = ui::Toggle("SHOW FPS", false, [engine](bool v)
    {
        if (engine) engine->setShowFps(v);
    });
    m_fps.position = Vec2(x, y);
    m_fps.size = Vec2(panelW - 80.f, 46.f);
    y += 70.f;

    m_back = ui::Button("BACK", [this] { this->stack().pop(); });
    m_back.position = Vec2(x, y);
    m_back.size = Vec2(panelW - 80.f, 52.f);
}

bool SettingsState::handleEvent(const sf::Event& event)
{
    Vec2 pos;
    bool pressed = false, released = false;
    if (pointerFromEvent(event, pos, pressed, released))
    {
        const bool down = event.type != sf::Event::MouseButtonReleased &&
                          event.type != sf::Event::TouchEnded;
        m_master.onPointer(pos, pressed, released, down);
        m_music.onPointer(pos, pressed, released, down);
        m_sfx.onPointer(pos, pressed, released, down);
        m_mute.onPointer(pos, pressed, released, down);
        m_fps.onPointer(pos, pressed, released, down);
        m_back.onPointer(pos, pressed, released, down);
        return true;
    }

    if (event.type == sf::Event::KeyPressed &&
        (event.key.code == sf::Keyboard::Escape ||
         event.key.code == sf::Keyboard::BackSpace))
    {
       this->stack().pop();
        return true;
    }
    return false;
}

bool SettingsState::update(float dt)
{
    (void)dt;
    return false; // block states below
}

void SettingsState::render(double alpha)
{
    (void)alpha;
    sf::RenderTarget& target = *this->context().window;

    m_panel.draw(target, m_theme);
    m_title.draw(target, m_theme);
    m_master.draw(target, m_theme);
    m_music.draw(target, m_theme);
    m_sfx.draw(target, m_theme);
    m_mute.draw(target, m_theme);
    m_fps.draw(target, m_theme);
    m_back.draw(target, m_theme);
}

} // namespace game
