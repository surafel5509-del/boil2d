#include <game/Gameplay.hpp>
#include <game/Game.hpp>

namespace game
{

using namespace boil2d;

// ================================================================== player
PlayerBehavior::PlayerBehavior(GameData& data, Scene& scene)
: m_data(data), m_scene(&scene)
{
}

void PlayerBehavior::onAttach()
{
    m_body = owner->get<PhysicsComponent>();
    m_sprite = owner->get<SpriteComponent>();
    m_particles = owner->get<ParticleEmitterComponent>();
    if (owner->get<Transform>())
        m_spawnPoint = owner->get<Transform>()->position;
}

void PlayerBehavior::onUpdate(float dt)
{
    if (m_dead || !m_body) return;

    Context& ctx = m_scene->context();
    InputManager& input = *ctx.input;

    // ---------------- movement
    float axis = input.axis("left", "right");
    if (std::fabs(axis) < 0.01f) axis = input.stick().x;
    axis = clamp(axis, -1.f, 1.f);

    const Vec2 vel = m_body->velocity();
    const float targetSpeed = axis * 270.f;
    const float accel = m_body->onGroundProbe() ? 2200.f : 1300.f;
    const float newVx = approach(vel.x, targetSpeed, accel * dt);
    m_body->setVelocity(Vec2(newVx, vel.y));

    if (std::fabs(axis) > 0.1f)
    {
        m_facing = axis > 0.f ? 1 : -1;
        if (m_sprite) m_sprite->sprite.setColor(m_facing > 0 ? sf::Color::White : sf::Color(200, 220, 255));
    }

    // ---------------- ground / coyote / jump buffering
    const bool grounded = m_body->onGroundProbe();
    m_coyote = grounded ? 0.11f : std::max(0.f, m_coyote - dt);

    if (input.pressed("jump")) m_jumpBuffer = 0.13f;
    else m_jumpBuffer = std::max(0.f, m_jumpBuffer - dt);

    if (m_jumpBuffer > 0.f && m_coyote > 0.f)
    {
        m_jumpBuffer = 0.f;
        m_coyote = 0.f;
        const Vec2 v = m_body->velocity();
        m_body->setVelocity(Vec2(v.x, -560.f));

        if (m_particles)
        {
            m_particles->config.position = owner->get<Transform>()->position + Vec2(0.f, 18.f);
            m_particles->burst(6);
        }
        ctx.audio->playSound("sfx/jump", 70.f);
    }

    // ---------------- squash & stretch
    if (Transform* t = owner->get<Transform>())
    {
        const float vy = m_body->velocity().y;
        const float stretch = clamp(1.f + vy / 2600.f, 0.82f, 1.22f);
        t->scale = Vec2(2.f / (1.f + stretch), stretch);
    }

    // ---------------- invulnerability blink
    if (m_invulnerable > 0.f)
    {
        m_invulnerable -= dt;
        m_blink += dt;
        if (m_sprite)
        {
            const bool visible = static_cast<int>(m_blink * 12.f) % 2 == 0;
            m_sprite->visible = visible || m_invulnerable <= 0.f;
        }
        if (m_invulnerable <= 0.f && m_sprite) m_sprite->visible = true;
    }

    // ---------------- fell out of the world
    if (Transform* t = owner->get<Transform>())
        if (t->position.y > m_scene->tileMap()->pixelSize().y + 240.f)
            hurt();
}

void PlayerBehavior::onCollision(const ContactInfo& info, bool began)
{
    if (!began || m_dead) return;

    Entity* other = reinterpret_cast<Entity*>(
        info.userDataA == static_cast<void*>(owner) ? info.userDataB : info.userDataA);

    // Terrain dust on hard landing.
    if (!other && m_body && m_body->velocity().y > 330.f)
    {
        if (m_particles)
        {
            m_particles->config.position = owner->get<Transform>()->position + Vec2(0.f, 18.f);
            m_particles->burst(8);
        }
        m_scene->context().audio->playSound("sfx/land", 55.f);
    }
}

void PlayerBehavior::hurt()
{
    if (m_invulnerable > 0.f || m_dead) return;

    m_data.lives -= 1;
    m_scene->context().audio->playSound("sfx/hit", 85.f);

    if (m_data.lives <= 0)
    {
        m_dead = true;
        if (m_sprite) m_sprite->visible = false;
        if (m_particles)
        {
            m_particles->config.colorStart = sf::Color(120, 200, 255);
            m_particles->config.colorEnd = sf::Color(40, 80, 160, 0);
            m_particles->config.position = owner->get<Transform>()->position;
            m_particles->burst(26);
        }
        if (onDeath) onDeath();
    }
    else
    {
        respawn();
        if (onRespawn) onRespawn();
    }
}

void PlayerBehavior::bounce(float strength)
{
    if (!m_body) return;
    const Vec2 v = m_body->velocity();
    m_body->setVelocity(Vec2(v.x, -strength));
}

void PlayerBehavior::respawn()
{
    if (!m_body) return;
    Transform* t = owner->get<Transform>();
    if (t) t->snapTo(m_spawnPoint);
    m_body->syncToPhysics();
    m_invulnerable = 1.8f;
    m_blink = 0.f;
    if (m_sprite) m_sprite->visible = true;
}

// ================================================================== enemy
EnemyBehavior::EnemyBehavior(Scene& scene, float patrolRange, float speed)
: m_scene(&scene), m_patrolRange(patrolRange), m_speed(speed)
{
}

void EnemyBehavior::onAttach()
{
    m_body = owner->get<PhysicsComponent>();
    m_sprite = owner->get<SpriteComponent>();
    if (owner->get<Transform>()) m_origin = owner->get<Transform>()->position;
}

void EnemyBehavior::onUpdate(float dt)
{
    (void)dt;
    if (!m_alive || !m_body) return;

    m_body->setVelocity(Vec2(m_direction * m_speed, m_body->velocity().y));

    const Transform* t = owner->get<Transform>();
    if (!t) return;

    // turn around at patrol limits
    if (t->position.x < m_origin.x - m_patrolRange) m_direction = 1.f;
    if (t->position.x > m_origin.x + m_patrolRange) m_direction = -1.f;

    // turn around at ledges
    const Vec2 probeFrom(t->position.x + m_direction * 26.f, t->position.y + 12.f);
    bool groundAhead = false;
    m_scene->physics().raycast(probeFrom, probeFrom + Vec2(0.f, 52.f),
        [&](const RayHit& hit) -> float
        {
            if (hit.fixture->IsSensor() || hit.userData == static_cast<void*>(owner)) return 1.f;
            groundAhead = true;
            return hit.fraction;
        });
    if (!groundAhead) m_direction *= -1.f;

    if (m_sprite) m_sprite->sprite.setColor(m_direction > 0 ? sf::Color(255, 190, 190) : sf::Color::White);
}

void EnemyBehavior::onCollision(const ContactInfo& info, bool began)
{
    if (!began || !m_alive) return;

    Entity* other = reinterpret_cast<Entity*>(
        info.userDataA == static_cast<void*>(owner) ? info.userDataB : info.userDataA);
    if (!other) return; // terrain

    if (other->tag == "player")
    {
        auto* player = other->get<PlayerBehavior>();
        if (!player || player->dead()) return;

        const Transform* enemyT = owner->get<Transform>();
        const Transform* playerT = other->get<Transform>();
        PhysicsComponent* playerBody = other->get<PhysicsComponent>();
        if (!enemyT || !playerT || !playerBody) return;

        const bool stomp = playerBody->velocity().y > 30.f &&
                           playerT->position.y < enemyT->position.y - 6.f;

        if (stomp)
        {
            die();
            player->bounce(430.f);
        }
        else
        {
            player->hurt();
        }
    }
    else if (other->tag.empty())
    {
        // wall hit → turn
        m_direction *= -1.f;
    }
}

void EnemyBehavior::die()
{
    if (!m_alive) return;
    m_alive = false;

    m_scene->context().audio->playSound("sfx/enemy", 75.f);

    // burst particles at death spot
    ParticleConfig cfg;
    cfg.position = owner->get<Transform>()->position;
    cfg.colorStart = sf::Color(255, 120, 110);
    cfg.colorEnd = sf::Color(160, 30, 40, 0);
    cfg.speedMin = 60.f;
    cfg.speedMax = 220.f;
    cfg.spreadDeg = 360.f;
    cfg.lifetimeMin = 0.3f;
    cfg.lifetimeMax = 0.7f;
    cfg.sizeStartMin = 4.f;
    cfg.sizeStartMax = 9.f;
    cfg.texture = &m_scene->context().resources->texture("art/particle");
    m_scene->particles().burst(cfg, 18);

    m_scene->destroyEntity(*owner);
}

// ================================================================== coin
CoinBehavior::CoinBehavior(Scene& scene, GameData& data, int value)
: m_scene(&scene), m_data(data), m_value(value)
{
}

void CoinBehavior::onAttach()
{
    m_phase = boil2d::rng().range(0.f, 6.28f);
}

void CoinBehavior::onUpdate(float dt)
{
    m_phase += dt * 3.f;
    if (Transform* t = owner->get<Transform>())
    {
        const float bob = std::sin(m_phase) * 3.5f;
        t->position.y += bob * dt * 6.f;
        const float s = 1.f + 0.08f * std::sin(m_phase * 1.7f);
        t->scale = Vec2(s, s);
    }
}

void CoinBehavior::onCollision(const ContactInfo& info, bool began)
{
    if (!began || m_collected) return;

    Entity* other = reinterpret_cast<Entity*>(
        info.userDataA == static_cast<void*>(owner) ? info.userDataB : info.userDataA);
    if (!other || other->tag != "player") return;

    m_collected = true;
    m_data.score += m_value;
    m_data.coins += 1;

    m_scene->context().audio->playSound("sfx/coin", 80.f);

    ParticleConfig cfg;
    cfg.position = owner->get<Transform>()->position;
    cfg.colorStart = sf::Color(255, 220, 110);
    cfg.colorEnd = sf::Color(255, 170, 40, 0);
    cfg.speedMin = 40.f;
    cfg.speedMax = 160.f;
    cfg.spreadDeg = 360.f;
    cfg.lifetimeMin = 0.25f;
    cfg.lifetimeMax = 0.55f;
    cfg.sizeStartMin = 3.f;
    cfg.sizeStartMax = 7.f;
    cfg.texture = &m_scene->context().resources->texture("art/particle");
    m_scene->particles().burst(cfg, 14);

    m_scene->destroyEntity(*owner);
}

// ================================================================== goal
GoalBehavior::GoalBehavior(Scene& scene)
: m_scene(&scene)
{
}

void GoalBehavior::onUpdate(float dt)
{
    m_spin += dt * 90.f;
    if (Transform* t = owner->get<Transform>()) t->rotation = m_spin;
}

void GoalBehavior::onCollision(const ContactInfo& info, bool began)
{
    if (!began) return;

    Entity* other = reinterpret_cast<Entity*>(
        info.userDataA == static_cast<void*>(owner) ? info.userDataB : info.userDataA);
    if (!other || other->tag != "player") return;

    if (onReached)
    {
        auto cb = onReached;
        onReached = nullptr;
        cb();
    }
}

// ================================================================== platform
MovingPlatformBehavior::MovingPlatformBehavior(Scene& scene, Vec2 direction,
                                               float range, float speed)
: m_scene(&scene), m_direction(normalized(direction)), m_range(range), m_speed(speed)
{
}

void MovingPlatformBehavior::onAttach()
{
    m_body = owner->get<PhysicsComponent>();
}

void MovingPlatformBehavior::onUpdate(float dt)
{
    if (!m_body) return;

    m_travelled += m_speed * dt;
    if (m_travelled >= m_range)
    {
        m_travelled = 0.f;
        m_sign *= -1.f;
    }
    m_body->setVelocity(m_direction * (m_speed * m_sign));
}

} // namespace game
