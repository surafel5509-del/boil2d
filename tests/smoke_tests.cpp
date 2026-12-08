////////////////////////////////////////////////////////////
// boil2d — engine core smoke tests
// Runs without SFML/graphics: exercises math, timers, config,
// the state stack, the particle simulation, animation timing
// and the Box2D physics wrapper (contacts, raycasts, queries).
//
//   ./build/smoke_tests
////////////////////////////////////////////////////////////
#include <boil2d/core/Math.hpp>
#include <boil2d/core/Logger.hpp>
#include <boil2d/core/Time.hpp>
#include <boil2d/core/Config.hpp>
#include <boil2d/core/StateStack.hpp>
#include <boil2d/graphics/Animation.hpp>
#include <boil2d/graphics/Particles.hpp>
#include <boil2d/physics/Physics.hpp>

#include <cstdio>
#include <string>

using namespace boil2d;

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond)                                                        \
    do                                                                     \
    {                                                                      \
        ++g_checks;                                                        \
        if (!(cond))                                                       \
        {                                                                  \
            ++g_failures;                                                  \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);    \
        }                                                                  \
    } while (0)

#define CHECK_NEAR(a, b, eps) CHECK(std::fabs((a) - (b)) <= (eps))

// ------------------------------------------------------------------ math
static void testMath()
{
    CHECK_NEAR(lerpf(0.f, 10.f, 0.5f), 5.f, 1e-5f);
    CHECK_NEAR(clamp(5.f, 0.f, 3.f), 3.f, 1e-5f);
    CHECK_NEAR(length(Vec2(3.f, 4.f)), 5.f, 1e-5f);
    CHECK_NEAR(length(normalized(Vec2(10.f, 0.f))), 1.f, 1e-5f);
    CHECK_NEAR(lerpAngle(350.f, 10.f, 0.5f), 360.f, 1e-3f);

    // easing endpoints
    CHECK_NEAR(ease::inOutCubic(0.f), 0.f, 1e-5f);
    CHECK_NEAR(ease::inOutCubic(1.f), 1.f, 1e-5f);
    CHECK_NEAR(ease::outBounce(1.f), 1.f, 1e-5f);

    // deterministic rng
    Random r1(42), r2(42);
    CHECK(r1.range(0, 1000) == r2.range(0, 1000));
    for (int i = 0; i < 100; ++i)
    {
        const float f = r1.range(-2.f, 7.f);
        CHECK(f >= -2.f && f <= 7.f);
    }

    CHECK_NEAR(approach(0.f, 10.f, 3.f), 3.f, 1e-5f);
    CHECK_NEAR(approach(9.f, 10.f, 3.f), 10.f, 1e-5f);
    CHECK(pointInRect(Vec2(5.f, 5.f), Rect(0.f, 0.f, 10.f, 10.f)));
}

// ------------------------------------------------------------------ time
static void testTime()
{
    Timer timer(0.5f, true);
    int fired = 0;
    for (int i = 0; i < 30; ++i)
        if (timer.update(0.1f)) ++fired;
    CHECK(fired == 6); // every 5 ticks over 3s

    Timer once(0.2f, false);
    CHECK(!once.update(0.1f));
    CHECK(once.update(0.15f));
    CHECK(!once.running());
}

// ------------------------------------------------------------------ config
static void testConfig()
{
    Config cfg;
    CHECK(cfg.parse(R"({
        "window": { "width": 800, "height": 600, "title": "t" },
        "audio": { "master": 80.5, "mute": true },
        "input": { "actions": { "jump": { "keys": ["Space"] } } }
    })"));

    CHECK(cfg.getInt("window/width") == 800);
    CHECK(cfg.getInt("window/missing", 42) == 42);
    CHECK(cfg.getString("window/title") == "t");
    CHECK_NEAR(cfg.getFloat("audio/master"), 80.5f, 1e-4f);
    CHECK(cfg.getBool("audio/mute") == true);
    CHECK(cfg.has("input/actions/jump"));
    CHECK(!cfg.has("input/actions/nope"));

    cfg.setInt("save/slot", 3);
    CHECK(cfg.getInt("save/slot") == 3);

    CHECK(!cfg.parse("{ this is not json"));
}

// ------------------------------------------------------------------ states
namespace
{
struct CountingState : State
{
    using State::State;
    int updates = 0;
    int renders = 0;
    bool opaque = true;

    bool handleEvent(const sf::Event&) override { return true; }
    bool update(float) override
    {
        ++updates;
        return opaque;
    }
    void render(double) override { ++renders; }
    bool isTranslucent() const override { return !opaque; }
};
} // namespace

static void testStateStack()
{
    Context ctx;
    StateStack stack(ctx);

    int built = 0;
    stack.registerFactory(1, [&](StateStack& s, Context& c)
    {
        ++built;
        return std::make_unique<CountingState>(s, c);
    });

    stack.push(1);
    stack.push(1);
    CHECK(built == 0); // deferred

    stack.update(0.016f);
    CHECK(built == 2);
    CHECK(stack.size() == 2);

    stack.render(1.0);
    stack.pop();
    stack.update(0.016f); // applies the pop
    CHECK(stack.size() == 1);

    stack.clear();
    stack.update(0.016f);
    CHECK(stack.isEmpty());
    CHECK(stack.topId() == 0);
}

// ------------------------------------------------------------------ particles
static void testParticles()
{
    ParticleSystem ps(256);

    ParticleConfig cfg;
    cfg.lifetimeMin = cfg.lifetimeMax = 0.5f;
    cfg.speedMin = cfg.speedMax = 10.f;
    cfg.emissionRate = 0.f; // manual only

    ps.burst(cfg, 100);
    CHECK(ps.aliveCount() == 100);

    ps.update(0.25f);
    CHECK(ps.aliveCount() == 100);

    ps.update(0.4f); // all dead by now
    CHECK(ps.aliveCount() == 0);

    // continuous emitter
    cfg.emissionRate = 20.f;
    EmitterHandle h = ps.addEmitter(cfg);
    CHECK(h.valid());
    for (int i = 0; i < 30; ++i) ps.update(0.1f); // 3s * 20/s = 60 emitted, decayed…
    CHECK(ps.aliveCount() > 0);
    ps.removeEmitter(h);
    ps.clear();
    CHECK(ps.aliveCount() == 0);
}

// ------------------------------------------------------------------ animation
static void testAnimation()
{
    Animation anim("walk");
    anim.addFrame(Recti(0, 0, 32, 32), 0.1f);
    anim.addFrame(Recti(32, 0, 32, 32), 0.1f);
    anim.addFrame(Recti(64, 0, 32, 32), 0.1f);

    CHECK_NEAR(anim.duration(), 0.3f, 1e-5f);
    CHECK(anim.frameAt(0.05f).left == 0);
    CHECK(anim.frameAt(0.15f).left == 32);
    CHECK(anim.frameAt(0.25f).left == 64);
    CHECK(anim.frameAt(0.35f).left == 0); // loops

    anim.setLooping(false);
    CHECK(anim.frameAt(5.f).left == 64); // clamps at last

    Animator animator;
    animator.add(anim);
    CHECK(animator.play("walk"));
    CHECK(!animator.play("walk"));         // already playing
    CHECK(!animator.play("missing"));      // unknown
}

// ------------------------------------------------------------------ physics
static void testPhysics()
{
    PhysicsWorld world(Vec2(0.f, 9.8f), 32.f);

    // ground
    BodyDef2 groundDef;
    groundDef.type = BodyType::Static;
    groundDef.position = Vec2(0.f, 320.f);
    groundDef.boxSize = Vec2(640.f, 32.f);
    world.createBox(groundDef);

    // falling box
    BodyDef2 boxDef;
    boxDef.type = BodyType::Dynamic;
    boxDef.position = Vec2(0.f, 100.f);
    boxDef.boxSize = Vec2(32.f, 32.f);
    boxDef.userData = reinterpret_cast<void*>(0x1234);
    b2Body* box = world.createBox(boxDef);
    CHECK(box != nullptr);

    int contacts = 0;
    world.setContactCallback([&](const ContactInfo& info, bool began)
    {
        if (began && info.userDataA == reinterpret_cast<void*>(0x1234)) ++contacts;
        if (began && info.userDataB == reinterpret_cast<void*>(0x1234)) ++contacts;
    });

    for (int i = 0; i < 240; ++i) world.step(1.f / 60.f); // 4 seconds
    CHECK(contacts >= 1);

    // box (32px tall) must come to rest on the ground whose top is at y=304,
    // so the box center settles at 304 - 16 = 288.
    const Vec2 pos = world.toPixels(box->GetPosition());
    CHECK_NEAR(pos.y, 288.f, 8.f);
    CHECK(std::fabs(world.toPixels(box->GetLinearVelocity()).y) < 4.f);

    // raycast downward from above the box should hit the box
    bool hitSomething = false;
    float bestFraction = 2.f;
    world.raycast(Vec2(0.f, 0.f), Vec2(0.f, 290.f), [&](const RayHit& hit) -> float
    {
        hitSomething = true;
        if (hit.fraction < bestFraction) bestFraction = hit.fraction;
        return hit.fraction;
    });
    CHECK(hitSomething);
    CHECK(bestFraction < 1.f);

    // point query finds the ground
    int found = 0;
    world.queryPoint(Vec2(0.f, 318.f), 8.f, [&](b2Fixture*)
    {
        ++found;
        return true;
    });
    CHECK(found > 0);

    // unit conversion round-trip
    const Vec2 px(320.f, -64.f);
    const Vec2 rt = world.toPixels(world.toMeters(px));
    CHECK_NEAR(rt.x, px.x, 1e-3f);
    CHECK_NEAR(rt.y, px.y, 1e-3f);
}

// ------------------------------------------------------------------ main
int main()
{
    Logger::setLevel(LogLevel::Warn);

    testMath();
    testTime();
    testConfig();
    testStateStack();
    testParticles();
    testAnimation();
    testPhysics();

    std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
