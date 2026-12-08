#include <boil2d/physics/Physics.hpp>
#include <boil2d/graphics/DebugDraw.hpp>
#include <boil2d/core/Logger.hpp>

namespace boil2d
{

// ------------------------------------------------------------------ listener
class PhysicsWorld::ContactListener : public b2ContactListener
{
public:
    explicit ContactListener(PhysicsWorld& owner) : m_owner(owner) {}

    void BeginContact(b2Contact* contact) override { dispatch(contact, true); }
    void EndContact(b2Contact* contact) override { dispatch(contact, false); }

private:
    void dispatch(b2Contact* contact, bool began)
    {
        if (!m_owner.m_contactCallback) return;

        ContactInfo info;
        info.fixtureA = contact->GetFixtureA();
        info.fixtureB = contact->GetFixtureB();
        info.userDataA = reinterpret_cast<void*>(info.fixtureA->GetBody()->GetUserData().pointer);
        info.userDataB = reinterpret_cast<void*>(info.fixtureB->GetBody()->GetUserData().pointer);
        info.sensorContact = info.fixtureA->IsSensor() || info.fixtureB->IsSensor();
        m_owner.m_contactCallback(info, began);
    }

    PhysicsWorld& m_owner;
};

// ------------------------------------------------------------------ world
PhysicsWorld::PhysicsWorld(Vec2 gravity, float pixelsPerMeter)
: m_ptm(pixelsPerMeter)
{
    m_world = new b2World(b2Vec2(gravity.x, gravity.y));
    m_listener = new ContactListener(*this);
    m_world->SetContactListener(m_listener);
}

PhysicsWorld::~PhysicsWorld()
{
    delete m_world;
    delete m_listener;
}

void PhysicsWorld::step(float dt, int velocityIterations, int positionIterations)
{
    m_world->Step(dt, velocityIterations, positionIterations);
}

void PhysicsWorld::setGravity(const Vec2& gravity)
{
    m_world->SetGravity(b2Vec2(gravity.x, gravity.y));
}

Vec2 PhysicsWorld::gravity() const
{
    const b2Vec2 g = m_world->GetGravity();
    return Vec2(g.x, g.y);
}

b2Vec2 PhysicsWorld::toMeters(const Vec2& pixels) const
{
    return b2Vec2(pixels.x / m_ptm, pixels.y / m_ptm);
}

Vec2 PhysicsWorld::toPixels(const b2Vec2& meters) const
{
    return Vec2(meters.x * m_ptm, meters.y * m_ptm);
}

b2Body* PhysicsWorld::createBody(const BodyDef2& def)
{
    b2BodyDef bd;
    switch (def.type)
    {
        case BodyType::Static:    bd.type = b2_staticBody; break;
        case BodyType::Kinematic: bd.type = b2_kinematicBody; break;
        case BodyType::Dynamic:   bd.type = b2_dynamicBody; break;
    }
    bd.position = toMeters(def.position);
    bd.angle = def.angleDeg * (PI / 180.f);
    bd.fixedRotation = def.fixedRotation;
    bd.bullet = def.bullet;
    bd.linearDamping = def.linearDamping;
    bd.angularDamping = def.angularDamping;
    bd.allowSleep = def.allowSleep;
    bd.userData.pointer = reinterpret_cast<uintptr_t>(def.userData);

    return m_world->CreateBody(&bd);
}

namespace
{
b2FixtureDef makeFixtureDef(const BodyDef2& def, const b2Shape* shape)
{
    b2FixtureDef fd;
    fd.shape = shape;
    fd.density = def.density;
    fd.friction = def.friction;
    fd.restitution = def.restitution;
    fd.isSensor = def.sensor;
    fd.filter.categoryBits = def.categoryBits;
    fd.filter.maskBits = def.maskBits;
    fd.filter.groupIndex = def.groupIndex;
    return fd;
}
} // namespace

b2Body* PhysicsWorld::createBox(const BodyDef2& def)
{
    b2Body* body = createBody(def);

    b2PolygonShape shape;
    shape.SetAsBox(toMeters(Vec2(def.boxSize.x * 0.5f, 0.f)).x,
                   toMeters(Vec2(0.f, def.boxSize.y * 0.5f)).y);

    b2FixtureDef fd = makeFixtureDef(def, &shape);
    body->CreateFixture(&fd);
    return body;
}

b2Body* PhysicsWorld::createCircle(const BodyDef2& def)
{
    b2Body* body = createBody(def);

    b2CircleShape shape;
    shape.m_radius = def.circleRadius / m_ptm;

    b2FixtureDef fd = makeFixtureDef(def, &shape);
    body->CreateFixture(&fd);
    return body;
}

void PhysicsWorld::destroyBody(b2Body* body)
{
    if (body) m_world->DestroyBody(body);
}

b2Fixture* PhysicsWorld::addBoxFixture(b2Body* body, const BodyDef2& def, const Vec2& offsetPixels)
{
    b2PolygonShape shape;
    const Vec2 half = Vec2(def.boxSize.x * 0.5f, def.boxSize.y * 0.5f) / m_ptm;
    const b2Vec2 center = toMeters(offsetPixels);
    shape.SetAsBox(half.x, half.y, center, 0.f);

    b2FixtureDef fd = makeFixtureDef(def, &shape);
    return body->CreateFixture(&fd);
}

b2Fixture* PhysicsWorld::addCircleFixture(b2Body* body, const BodyDef2& def, const Vec2& offsetPixels)
{
    b2CircleShape shape;
    shape.m_radius = def.circleRadius / m_ptm;
    shape.m_p = toMeters(offsetPixels);

    b2FixtureDef fd = makeFixtureDef(def, &shape);
    return body->CreateFixture(&fd);
}

void PhysicsWorld::raycast(const Vec2& fromPixels, const Vec2& toPixels, const RayCallback& report) const
{
    const b2Vec2 from = toMeters(fromPixels);
    const b2Vec2 to = toMeters(toPixels);

    class Callback : public b2RayCastCallback
    {
    public:
        const PhysicsWorld& world;
        const RayCallback& report;

        Callback(const PhysicsWorld& w, const RayCallback& r) : world(w), report(r) {}

        float ReportFixture(b2Fixture* fixture, const b2Vec2& point,
                           const b2Vec2& normal, float fraction) override
        {
            RayHit hit;
            hit.point = world.toPixels(point);
            hit.normal = Vec2(normal.x, normal.y);
            hit.fraction = fraction;
            hit.fixture = fixture;
            hit.userData = reinterpret_cast<void*>(fixture->GetBody()->GetUserData().pointer);
            return report(hit);
        }
    };

    Callback cb(*this, report);
    m_world->RayCast(&cb, from, to);
}

void PhysicsWorld::queryPoint(const Vec2& pointPixels, float radiusPixels,
                              const std::function<bool(b2Fixture*)>& report) const
{
    class Callback : public b2QueryCallback
    {
    public:
        const std::function<bool(b2Fixture*)>& report;
        explicit Callback(const std::function<bool(b2Fixture*)>& r) : report(r) {}

        bool ReportFixture(b2Fixture* fixture) override { return report(fixture); }
    };

    const b2Vec2 center = toMeters(pointPixels);
    const float r = radiusPixels / m_ptm;
    b2AABB aabb;
    aabb.lowerBound = b2Vec2(center.x - r, center.y - r);
    aabb.upperBound = b2Vec2(center.x + r, center.y + r);

    Callback cb(report);
    m_world->QueryAABB(&cb, aabb);
}

void PhysicsWorld::setDebugDraw(DebugDraw& draw)
{
    m_debugDraw = &draw;
    m_world->SetDebugDraw(&draw);
}

void PhysicsWorld::clearDebugDraw()
{
    m_debugDraw = nullptr;
    m_world->SetDebugDraw(nullptr);
}

void PhysicsWorld::drawDebug(sf::RenderTarget& target)
{
    if (!m_debugDraw) return;
    m_debugDraw->drawWorld(*m_world, target);
}

} // namespace boil2d
