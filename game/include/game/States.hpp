////////////////////////////////////////////////////////////
// boil2d demo — game states
// Title / Settings / Play / Pause / GameOver.
////////////////////////////////////////////////////////////
#ifndef GAME_STATES_HPP
#define GAME_STATES_HPP

#include <boil2d/boil2d.hpp>
#include <boil2d/ui/UI.hpp>

#include <game/Game.hpp>

#include <memory>
#include <vector>

namespace game
{

using DataPtr = std::shared_ptr<GameData>;

/// Shared UI theme built from config + resources.
boil2d::ui::Theme makeTheme(boil2d::Context& context);

/// Extract a screen-space pointer position + edge flags from an event.
/// Returns false for non-pointer events.
bool pointerFromEvent(const sf::Event& event, boil2d::Vec2& pos,
                      bool& pressed, bool& released);

/// Simple twinkling starfield used behind menus and the level.
class Starfield
{
public:
    void generate(boil2d::Vec2 area, int count);
    void update(float dt, float scrollSpeed);
    void draw(sf::RenderTarget& target, boil2d::Vec2 origin) const;

private:
    struct Star
    {
        boil2d::Vec2 position;
        float depth;      // 0.2 .. 1 parallax factor
        float size;
        float twinkle;
    };
    std::vector<Star> m_stars;
    boil2d::Vec2 m_area;
    float m_time = 0.f;
};

// ================================================================== title
class TitleState : public boil2d::State
{
public:
    TitleState(boil2d::StateStack& stack, boil2d::Context& context, DataPtr data);

    bool handleEvent(const sf::Event& event) override;
    bool update(float dt) override;
    void render(double alpha) override;

private:
    void startGame();

    DataPtr m_data;
    boil2d::ui::Theme m_theme;
    boil2d::ui::Menu m_menu;
    Starfield m_stars;
    boil2d::Transition m_transition;
    float m_titleBob = 0.f;
};

// ================================================================== settings
class SettingsState : public boil2d::State
{
public:
    SettingsState(boil2d::StateStack& stack, boil2d::Context& context);

    bool handleEvent(const sf::Event& event) override;
    bool update(float dt) override;
    void render(double alpha) override;
    bool isTranslucent() const override { return true; }

private:
    boil2d::ui::Theme m_theme;
    boil2d::ui::Panel m_panel;
    boil2d::ui::Label m_title;
    boil2d::ui::Slider m_master, m_music, m_sfx;
    boil2d::ui::Toggle m_mute, m_fps;
    boil2d::ui::Button m_back;
    boil2d::Transition m_transition;
};

// ================================================================== play
class PlayState : public boil2d::State
{
public:
    PlayState(boil2d::StateStack& stack, boil2d::Context& context, DataPtr data);
    ~PlayState() override;

    bool handleEvent(const sf::Event& event) override;
    bool update(float dt) override;
    void render(double alpha) override;
    void onPause() override;
    void onResume() override;

private:
    void setupHud();
    void updateHud();

    DataPtr m_data;
    boil2d::ui::Theme m_theme;

    std::unique_ptr<boil2d::Scene> m_scene;
    boil2d::Camera m_camera;
    boil2d::DebugDraw m_debugDraw;
    bool m_debugPhysics = false;

    class PlayerBehavior* m_player = nullptr;
    boil2d::Vec2 m_cameraTarget;

    Starfield m_stars;
    boil2d::Transition m_transition;

    boil2d::ui::Label m_scoreLabel, m_livesLabel, m_coinsLabel, m_hintLabel;
    boil2d::ui::ProgressBar m_progress;

    bool m_pendingGameOver = false;
    bool m_pendingVictory = false;
    float m_introTimer = 2.5f;
};

// ================================================================== pause
class PauseState : public boil2d::State
{
public:
    PauseState(boil2d::StateStack& stack, boil2d::Context& context);

    bool handleEvent(const sf::Event& event) override;
    bool update(float dt) override;
    void render(double alpha) override;
    bool isTranslucent() const override { return true; }

private:
    boil2d::ui::Theme m_theme;
    boil2d::ui::Panel m_panel;
    boil2d::ui::Label m_title;
    boil2d::ui::Menu m_menu;
};

// ================================================================== game over
class GameOverState : public boil2d::State
{
public:
    GameOverState(boil2d::StateStack& stack, boil2d::Context& context, DataPtr data);

    bool handleEvent(const sf::Event& event) override;
    bool update(float dt) override;
    void render(double alpha) override;

private:
    DataPtr m_data;
    boil2d::ui::Theme m_theme;
    boil2d::ui::Label m_headline, m_summary;
    boil2d::ui::Menu m_menu;
    Starfield m_stars;
    boil2d::Transition m_transition;
    float m_bob = 0.f;
};

} // namespace game

#endif // GAME_STATES_HPP
