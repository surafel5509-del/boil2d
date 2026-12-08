#include <boil2d/scene/Components.hpp>
#include <boil2d/scene/Scene.hpp>

#include <cmath>

namespace boil2d
{

// ------------------------------------------------------------------ sprite
void SpriteComponent::render(sf::RenderTarget& target, double alpha)
{
    if (!visible || !owner) return;

    Transform* t = owner->get<Transform>();
    if (t)
    {
        sprite.setPosition(t->interpolated(alpha));
        sprite.setRotation(t->interpolatedRotation(alpha));
        sprite.setScale(t->interpolatedScale(alpha));
    }
    target.draw(sprite);
}

void SpriteComponent::drawAt(sf::RenderTarget& target, const Vec2& pos, float rotationDeg, const Vec2& scl)
{
    const Vec2 oldPos = sprite.getPosition();
    const float oldRot = sprite.getRotation();
    const Vec2 oldScale = sprite.getScale();

    sprite.setPosition(pos);
    sprite.setRotation(rotationDeg);
    sprite.setScale(scl);
    target.draw(sprite);

    sprite.setPosition(oldPos);
    sprite.setRotation(oldRot);
    sprite.setScale(oldScale);
}

// ------------------------------------------------------------------ animator
void AnimatorComponent::update(float dt)
{
    if (!m_sprite && owner) m_sprite = owner->get<SpriteComponent>();
    animator.update(dt);
    if (m_sprite) animator.applyTo(m_sprite->sprite);
}

// ------------------------------------------------------------------ physics
PhysicsComponent::~PhysicsComponent()
{
    if (m_body && m_world) m_world->destroyBody(m_body);
}

void PhysicsComponent::init(Scene& scene, const BodyDef2& def, bool circle)
{
    BodyDef2 full = def;
    full.userData = owner;
    m_world = &scene.physics();
    m_body = circle ? m_world->createCircle(full) : m_world->createBox(full);
}

void PhysicsComponent::syncFromPhysics()
{
    if (!m_body || !owner) return;
    Transform* t = owner->get<Transform>();
    if (!t) return;

    const b2Vec2 pos = m_body->GetPosition();
    t->position = m_world->toPixels(pos);
    t->rotation = m_body->GetAngle() * (180.f / PI);
}

void PhysicsComponent::syncToPhysics()
{
    if (!m_body || !owner) return;
    Transform* t = owner->get<Transform>();
    if (!t) return;

    m_body->SetTransform(m_world->toMeters(t->position), t->rotation * (PI / 180.f));
    m_body->SetLinearVelocity(b2Vec2(0.f, 0.f));
}

void PhysicsComponent::setVelocity(const Vec2& pixelsPerSecond)
{
    if (!m_body) return;
    const b2Vec2 v = m_world->toMeters(pixelsPerSecond);
    m_body->SetLinearVelocity(v);
}

Vec2 PhysicsComponent::velocity() const
{
    if (!m_body) return Vec2(0.f, 0.f);
    return m_world->toPixels(m_body->GetLinearVelocity());
}

void PhysicsComponent::applyImpulse(const Vec2& pixelsPerSecondChange)
{
    if (!m_body) return;
    const b2Vec2 impulse = m_body->GetMass() * m_world->toMeters(pixelsPerSecondChange);
    m_body->ApplyLinearImpulseToCenter(impulse, true);
}

void PhysicsComponent::setGravityScale(float scale)
{
    if (m_body) m_body->SetGravityScale(scale);
}

void PhysicsComponent::setSensor(bool sensor)
{
    if (!m_body) return;
    for (b2Fixture* f = m_body->GetFixtureList(); f; f = f->GetNext())
        f->SetSensor(sensor);
}

bool PhysicsComponent::onGroundProbe(float tolerancePixels) const
{
    if (!m_body || !m_world || !owner) return false;

    const Vec2 pos = m_world->toPixels(m_body->GetPosition());
    const Transform* t = owner->get<Transform>();

    // Approximate foot distance from shape extents.
    float footOffset = 16.f;
    if (const b2Fixture* f = m_body->GetFixtureList())
    {
        const b2Shape* shape = f->GetShape();
        if (shape->GetType() == b2Shape::e_polygon)
        {
            const b2PolygonShape* poly = static_cast<const b2PolygonShape*>(shape);
            float maxY = 0.f;
            for (int i = 0; i < poly->m_count; ++i)
                maxY = std::max(maxY, poly->m_vertices[i].y);
            footOffset = maxY * m_world->pixelsPerMeter();
        }
        else if (shape->GetType() == b2Shape::e_circle)
        {
            footOffset = static_cast<const b2CircleShape*>(shape)->m_radius *
                         m_world->pixelsPerMeter();
        }
    }
    (void)t;

    const Vec2 from = pos;
    const Vec2 to = pos + Vec2(0.f, footOffset + tolerancePixels);

    bool grounded = false;
    m_world->raycast(from, to, [&](const RayHit& hit) -> float
    {
        if (hit.userData == owner || hit.fixture->IsSensor()) return 1.f; // ignore self & sensors
        grounded = true;
        return hit.fraction; // clip to closest
    });
    return grounded;
}

// ------------------------------------------------------------------ particles
void ParticleEmitterComponent::init(Scene& scene)
{
    m_system = &scene.particles();
    m_attached = true;
}

void ParticleEmitterComponent::burst(int count)
{
    if (!m_system || !owner) return;

    Transform* t = owner->get<Transform>();
    ParticleConfig c = config;
    if (t) c.position = t->interpolated(1.0);
    m_system->burst(c, count);
}

void ParticleEmitterComponent::update(float dt)
{
    (void)dt;
    if (!m_system || !owner) return;

    Transform* t = owner->get<Transform>();
    const Vec2 pos = t ? t->position : config.position;

    if (autoEmit)
    {
        if (!m_handle.valid())
        {
            ParticleConfig c = config;
            c.position = pos;
            m_handle = m_system->addEmitter(c);
        }
        else
        {
            m_system->moveEmitter(m_handle, pos);
        }
    }
}

} // namespace boil2d
