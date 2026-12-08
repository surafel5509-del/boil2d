////////////////////////////////////////////////////////////
// boil2d — Physics
// Box2D world wrapper: pixel-space authoring with a
// pixels-per-meter ratio, contact events, queries, body
// factory helpers and debug rendering.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_PHYSICS_PHYSICS_HPP
#define BOIL2D_PHYSICS_PHYSICS_HPP

#include <boil2d/core/Math.hpp>

#include <box2d/box2d.h>

#include <cstdint>
#include <functional>

namespace sf { class RenderTarget; }

namespace boil2d
{

class DebugDraw;

enum class BodyType
{
    Static,
    Kinematic,
    Dynamic
};

/// Human-friendly body/fixture description. Positions are in PIXELS.
struct BodyDef2
{
    BodyType type = BodyType::Static;
    Vec2 position{0.f, 0.f};
    float angleDeg = 0.f;

    // fixture defaults (used by factory helpers)
    Vec2 boxSize{32.f, 32.f};       // full width/height in pixels
    float circleRadius = 16.f;      // pixels
    float density = 1.f;
    float friction = 0.3f;
    float restitution = 0.f;
    bool sensor = false;
    std::uint16_t categoryBits = 0x0001;
    std::uint16_t maskBits = 0xFFFF;
    std::int16_t groupIndex = 0;

    // body options
    bool fixedRotation = true;
    bool bullet = false;
    float linearDamping = 0.f;
    float angularDamping = 0.f;
    bool allowSleep = true;

    void* userData = nullptr;       // game-side pointer (e.g. Entity*)
};

/// Payload delivered to contact callbacks.
struct ContactInfo
{
    void* userDataA = nullptr;
    void* userDataB = nullptr;
    b2Fixture* fixtureA = nullptr;
    b2Fixture* fixtureB = nullptr;
    bool sensorContact = false;
};

/// Result of a raycast query.
struct RayHit
{
    Vec2 point;
    Vec2 normal;
    float fraction = 0.f;
    b2Fixture* fixture = nullptr;
    void* userData = nullptr;
};

class PhysicsWorld
{
public:
    /// `gravity` in world units is applied as-is to Box2D (meters/s²).
    PhysicsWorld(Vec2 gravity = Vec2(0.f, 9.8f), float pixelsPerMeter = 32.f);
    ~PhysicsWorld();

    PhysicsWorld(const PhysicsWorld&) = delete;
    PhysicsWorld& operator=(const PhysicsWorld&) = delete;

    // -------------------------------------------------- simulation
    void step(float dt, int velocityIterations = 8, int positionIterations = 3);
    void setGravity(const Vec2& gravity);
    Vec2 gravity() const;

    // -------------------------------------------------- units
    float pixelsPerMeter() const { return m_ptm; }
    b2Vec2 toMeters(const Vec2& pixels) const;
    Vec2 toPixels(const b2Vec2& meters) const;

    // -------------------------------------------------- bodies
    b2Body* createBody(const BodyDef2& def);
    /// Convenience factories (fixture follows `def` shape settings).
    b2Body* createBox(const BodyDef2& def);
    b2Body* createCircle(const BodyDef2& def);
    void destroyBody(b2Body* body);

    /// Add a box fixture to an existing body. Size/offset in pixels.
    b2Fixture* addBoxFixture(b2Body* body, const BodyDef2& def, const Vec2& offsetPixels);
    b2Fixture* addCircleFixture(b2Body* body, const BodyDef2& def, const Vec2& offsetPixels);

    // -------------------------------------------------- contacts
    using ContactCallback = std::function<void(const ContactInfo&, bool began)>;
    void setContactCallback(ContactCallback cb) { m_contactCallback = std::move(cb); }

    /// `report` return value: new clip fraction (0 = terminate, 1 = continue).
    using RayCallback = std::function<float(const RayHit&)>;
    void raycast(const Vec2& fromPixels, const Vec2& toPixels, const RayCallback& report) const;

    /// Point query over a circle. Return false from `report` to stop.
    void queryPoint(const Vec2& pointPixels, float radiusPixels,
                    const std::function<bool(b2Fixture*)>& report) const;

    // -------------------------------------------------- debug
    void setDebugDraw(DebugDraw& draw);
    void clearDebugDraw();
    void drawDebug(sf::RenderTarget& target);

    b2World& world() { return *m_world; }

private:
    class ContactListener;

    b2World* m_world = nullptr;
    ContactListener* m_listener = nullptr;
    ContactCallback m_contactCallback;
    DebugDraw* m_debugDraw = nullptr;
    float m_ptm = 32.f;
};

} // namespace boil2d

#endif // BOIL2D_PHYSICS_PHYSICS_HPP
