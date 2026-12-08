#include <game/Level.hpp>
#include <game/Game.hpp>
#include <game/Gameplay.hpp>

namespace game
{

using namespace boil2d;

LevelInfo buildLevel(Scene& scene, const std::string& path, GameData& data)
{
    LevelInfo info;

    auto tileMap = std::make_unique<TileMap>();
    if (!tileMap->loadFromFile(path, *scene.context().resources))
    {
        Logger::error("Level could not be loaded: " + path);
        return info;
    }

    info.bounds = Rect(0.f, 0.f, tileMap->pixelSize().x, tileMap->pixelSize().y);
    info.loaded = true;

    TileMap* map = tileMap.get();
    scene.setTileMap(std::move(tileMap));
    scene.buildTilePhysics();

    // ---------------------------------------------------------- spawns
    for (const TileMap::Object& obj : map->objectsOfType("player"))
    {
        Entity& e = scene.createEntity("player");
        Transform& t = *e.get<Transform>();
        t.snapTo(obj.position + Vec2(16.f, 16.f));
        info.playerSpawn = t.position;

        SpriteComponent& sprite = e.add<SpriteComponent>();
        sprite.setTexture(scene.context().resources->texture("art/player"));
        sprite.sprite.setOrigin(16.f, 16.f);
        sprite.z = 10;

        BodyDef2 def;
        def.type = BodyType::Dynamic;
        def.position = t.position;
        def.boxSize = Vec2(22.f, 30.f);
        def.density = 1.f;
        def.friction = 0.15f;
        def.restitution = 0.f;
        def.fixedRotation = true;
        def.categoryBits = 0x0002;
        def.allowSleep = false;

        PhysicsComponent& body = e.add<PhysicsComponent>();
        body.init(scene, def);
        body.setGravityScale(1.55f);

        e.add<ParticleEmitterComponent>().init(scene);
        ParticleEmitterComponent& particles = *e.get<ParticleEmitterComponent>();
        particles.config.lifetimeMin = 0.25f;
        particles.config.lifetimeMax = 0.55f;
        particles.config.speedMin = 30.f;
        particles.config.speedMax = 120.f;
        particles.config.spreadDeg = 70.f;
        particles.config.angleDeg = -90.f;
        particles.config.sizeStartMin = 3.f;
        particles.config.sizeStartMax = 6.f;
        particles.config.sizeEndMin = 0.f;
        particles.config.sizeEndMax = 1.f;
        particles.config.colorStart = sf::Color(200, 230, 255, 200);
        particles.config.colorEnd = sf::Color(120, 160, 220, 0);
        particles.config.texture = &scene.context().resources->texture("art/particle");
        particles.config.additive = true;

        e.add<PlayerBehavior>(data, scene);
    }

    for (const TileMap::Object& obj : map->objectsOfType("coin"))
    {
        Entity& e = scene.createEntity("coin");
        Transform& t = *e.get<Transform>();
        t.snapTo(obj.center());

        SpriteComponent& sprite = e.add<SpriteComponent>();
        sprite.setTexture(scene.context().resources->texture("art/coin"));
        sprite.sprite.setOrigin(12.f, 12.f);
        sprite.z = 5;

        BodyDef2 def;
        def.type = BodyType::Static;
        def.position = t.position;
        def.circleRadius = 12.f;
        def.sensor = true;
        def.categoryBits = 0x0004;
        def.maskBits = 0x0002;

        PhysicsComponent& body = e.add<PhysicsComponent>();
        body.init(scene, def, true);

        e.add<CoinBehavior>(scene, data, 10);
        ++info.coinCount;
    }

    for (const TileMap::Object& obj : map->objectsOfType("enemy"))
    {
        Entity& e = scene.createEntity("enemy");
        Transform& t = *e.get<Transform>();
        t.snapTo(obj.position + Vec2(16.f, 16.f));

        SpriteComponent& sprite = e.add<SpriteComponent>();
        sprite.setTexture(scene.context().resources->texture("art/enemy"));
        sprite.sprite.setOrigin(16.f, 16.f);
        sprite.z = 8;

        BodyDef2 def;
        def.type = BodyType::Dynamic;
        def.position = t.position;
        def.boxSize = Vec2(26.f, 24.f);
        def.density = 1.f;
        def.friction = 0.4f;
        def.fixedRotation = true;
        def.categoryBits = 0x0008;

        PhysicsComponent& body = e.add<PhysicsComponent>();
        body.init(scene, def);

        e.add<EnemyBehavior>(scene, obj.getFloat("patrol", 150.f), obj.getFloat("speed", 70.f));
    }

    for (const TileMap::Object& obj : map->objectsOfType("goal"))
    {
        Entity& e = scene.createEntity("goal");
        Transform& t = *e.get<Transform>();
        t.snapTo(obj.center());

        SpriteComponent& sprite = e.add<SpriteComponent>();
        sprite.setTexture(scene.context().resources->texture("art/portal"));
        sprite.sprite.setOrigin(24.f, 24.f);
        sprite.z = 4;

        BodyDef2 def;
        def.type = BodyType::Static;
        def.position = t.position;
        def.boxSize = Vec2(36.f, 56.f);
        def.sensor = true;
        def.categoryBits = 0x0010;
        def.maskBits = 0x0002;

        PhysicsComponent& body = e.add<PhysicsComponent>();
        body.init(scene, def);

        e.add<GoalBehavior>(scene);
    }

    for (const TileMap::Object& obj : map->objectsOfType("platform"))
    {
        Entity& e = scene.createEntity("platform");
        Transform& t = *e.get<Transform>();
        t.snapTo(obj.center());

        SpriteComponent& sprite = e.add<SpriteComponent>();
        sprite.setTexture(scene.context().resources->texture("art/tiles"));
        sprite.sprite.setTextureRect(sf::IntRect(96, 0, 32, 32));
        sprite.sprite.setOrigin(16.f, 16.f);
        const Vec2 size(obj.getFloat("w", 128.f), obj.getFloat("h", 24.f));
        sprite.sprite.setScale(size.x / 32.f, size.y / 32.f);
        sprite.z = 6;

        BodyDef2 def;
        def.type = BodyType::Kinematic;
        def.position = t.position;
        def.boxSize = size;
        def.friction = 0.9f;
        def.categoryBits = 0x0020;

        PhysicsComponent& body = e.add<PhysicsComponent>();
        body.init(scene, def);

        const Vec2 dir(obj.getFloat("dx", 1.f), obj.getFloat("dy", 0.f));
        e.add<MovingPlatformBehavior>(scene, dir, obj.getFloat("range", 160.f),
                                      obj.getFloat("speed", 60.f));
    }

    Logger::info("Level ready: " + std::to_string(info.coinCount) + " coins");
    return info;
}

} // namespace game
