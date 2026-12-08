////////////////////////////////////////////////////////////
// boil2d demo — gameplay behaviors
// Player controller (coyote time, jump buffering, squash &
// stretch), patrolling enemies with stomp logic, pickups,
// goals and moving platforms.
////////////////////////////////////////////////////////////
#ifndef GAME_GAMEPLAY_HPP
#define GAME_GAMEPLAY_HPP

#include <boil2d/boil2d.hpp>

#include <functional>

namespace game
{

struct GameData;

// ------------------------------------------------------------------ player
class PlayerBehavior : public boil2d::Behavior
{
public:
    PlayerBehavior(GameData& data, boil2d::Scene& scene);

    void onAttach() override;
    void onUpdate(float dt) override;
    void onCollision(const boil2d::ContactInfo& info, bool began) override;

    void hurt();
    void bounce(float strength);
    bool dead() const { return m_dead; }
    void respawn();

    std::function<void()> onDeath;      // invoked once when lives run out
    std::function<void()> onRespawn;

private:
    GameData& m_data;
    boil2d::Scene* m_scene = nullptr;

    boil2d::PhysicsComponent* m_body = nullptr;
    boil2d::SpriteComponent* m_sprite = nullptr;
    boil2d::ParticleEmitterComponent* m_particles = nullptr;

    float m_coyote = 0.f;
    float m_jumpBuffer = 0.f;
    float m_invulnerable = 0.f;
    float m_blink = 0.f;
    bool m_dead = false;
    int m_facing = 1;
    boil2d::Vec2 m_spawnPoint;
};

// ------------------------------------------------------------------ enemy
class EnemyBehavior : public boil2d::Behavior
{
public:
    explicit EnemyBehavior(boil2d::Scene& scene, float patrolRange = 140.f, float speed = 70.f);

    void onAttach() override;
    void onUpdate(float dt) override;
    void onCollision(const boil2d::ContactInfo& info, bool began) override;
    void die();

private:
    boil2d::Scene* m_scene = nullptr;
    boil2d::PhysicsComponent* m_body = nullptr;
    boil2d::SpriteComponent* m_sprite = nullptr;

    float m_patrolRange;
    float m_speed;
    float m_direction = -1.f;
    boil2d::Vec2 m_origin;
    bool m_alive = true;
};

// ------------------------------------------------------------------ coin
class CoinBehavior : public boil2d::Behavior
{
public:
    explicit CoinBehavior(boil2d::Scene& scene, GameData& data, int value = 10);

    void onAttach() override;
    void onUpdate(float dt) override;
    void onCollision(const boil2d::ContactInfo& info, bool began) override;

private:
    boil2d::Scene* m_scene = nullptr;
    GameData& m_data;
    int m_value;
    float m_phase = 0.f;
    bool m_collected = false;
};

// ------------------------------------------------------------------ goal
class GoalBehavior : public boil2d::Behavior
{
public:
    explicit GoalBehavior(boil2d::Scene& scene);

    void onUpdate(float dt) override;
    void onCollision(const boil2d::ContactInfo& info, bool began) override;

    std::function<void()> onReached;

private:
    boil2d::Scene* m_scene = nullptr;
    float m_spin = 0.f;
};

// ------------------------------------------------------------------ platform
class MovingPlatformBehavior : public boil2d::Behavior
{
public:
    MovingPlatformBehavior(boil2d::Scene& scene, boil2d::Vec2 direction,
                           float range, float speed);

    void onAttach() override;
    void onUpdate(float dt) override;

private:
    boil2d::Scene* m_scene = nullptr;
    boil2d::PhysicsComponent* m_body = nullptr;
    boil2d::Vec2 m_direction;
    float m_range;
    float m_speed;
    float m_travelled = 0.f;
    float m_sign = 1.f;
};

} // namespace game

#endif // GAME_GAMEPLAY_HPP
