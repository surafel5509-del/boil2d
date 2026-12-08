#include <boil2d/scene/Scene.hpp>
#include <boil2d/core/Logger.hpp>

#include <algorithm>

namespace boil2d
{

Scene::Scene(Context& context)
: m_context(&context)
{
    m_physics.setContactCallback([this](const ContactInfo& info, bool began)
    {
        dispatchContact(info, began);
    });
}

Scene::~Scene() = default;

// ------------------------------------------------------------------ entities
Entity& Scene::createEntity(const std::string& tag)
{
    auto entity = std::make_unique<Entity>();
    entity->id = m_nextId++;
    entity->tag = tag;
    Entity& ref = *entity;
    m_entities.push_back(std::move(entity));

    // Give every entity a transform by default — it powers interpolation.
    ref.add<Transform>();
    return ref;
}

void Scene::destroyEntity(Entity& entity)
{
    entity.destroyed = true;
    entity.active = false;
    m_destroyList.push_back(&entity);
}

Entity* Scene::find(const std::string& tag)
{
    for (auto& e : m_entities)
        if (!e->destroyed && e->tag == tag) return e.get();
    return nullptr;
}

void Scene::forEach(const std::string& tag, const std::function<void(Entity&)>& fn)
{
    for (auto& e : m_entities)
        if (!e->destroyed && e->active && (tag.empty() || e->tag == tag))
            fn(*e);
}

void Scene::clear()
{
    m_entities.clear();
    m_destroyList.clear();
    m_particles.clear();
    m_tileMap.reset();
    // Bodies are owned by components; destroying entities destroys them.
}

// ------------------------------------------------------------------ tilemap
void Scene::buildTilePhysics()
{
    if (m_tileMap) m_tileMap->buildPhysics(m_physics);
}

// ------------------------------------------------------------------ simulation
void Scene::update(float dt)
{
    m_updating = true;

    // 1. snapshot transforms for render interpolation
    for (auto& e : m_entities)
    {
        if (!e->active || e->destroyed) continue;
        if (Transform* t = e->get<Transform>()) t->snapshot();
    }

    // 2. non-behavior components (animators, emitters, ...)
    for (auto& e : m_entities)
    {
        if (!e->active || e->destroyed) continue;
        for (auto& c : e->components())
        {
            if (!c->enabled) continue;
            if (dynamic_cast<Behavior*>(c.get())) continue;
            c->update(dt);
        }
    }

    // 3. behaviors
    for (auto& e : m_entities)
    {
        if (!e->active || e->destroyed) continue;
        for (auto& c : e->components())
            if (c->enabled && dynamic_cast<Behavior*>(c.get())) c->update(dt);
    }

    // 4. physics
    m_physics.step(dt);

    // 5. physics → transform sync
    for (auto& e : m_entities)
    {
        if (!e->active || e->destroyed) continue;
        if (PhysicsComponent* p = e->get<PhysicsComponent>())
            if (p->enabled) p->syncFromPhysics();
    }

    // 6. particles
    m_particles.update(dt);

    m_updating = false;
    flushDestroyed();
}

void Scene::render(sf::RenderTarget& target, double alpha)
{
    // tilemap under everything (parallax driven by m_renderOrigin)
    if (m_tileMap)
        m_tileMap->draw(target, m_renderOrigin);

    // sprites, z-sorted (stable)
    struct DrawItem { SpriteComponent* sprite; int z; };
    std::vector<DrawItem> items;
    for (auto& e : m_entities)
    {
        if (!e->active || e->destroyed) continue;
        if (SpriteComponent* s = e->get<SpriteComponent>())
            if (s->visible) items.push_back({s, s->z});
    }
    std::stable_sort(items.begin(), items.end(),
                     [](const DrawItem& a, const DrawItem& b) { return a.z < b.z; });
    for (const DrawItem& item : items)
        item.sprite->render(target, alpha);

    // particles above sprites
    m_particles.draw(target);

    // behavior overlays on top
    for (auto& e : m_entities)
    {
        if (!e->active || e->destroyed) continue;
        for (auto& c : e->components())
        {
            if (Behavior* b = dynamic_cast<Behavior*>(c.get()))
                if (b->enabled) b->render(target, alpha);
        }
    }
}

// ------------------------------------------------------------------ contacts
void Scene::dispatchContact(const ContactInfo& info, bool began)
{
    auto dispatchTo = [&](void* userData)
    {
        if (!userData) return;
        Entity* entity = static_cast<Entity*>(userData);
        if (entity->destroyed) return;
        for (auto& c : entity->components())
            if (c->enabled) c->onContact(info, began);
    };
    dispatchTo(info.userDataA);
    dispatchTo(info.userDataB);
}

void Scene::flushDestroyed()
{
    if (m_destroyList.empty()) return;

    for (Entity* dead : m_destroyList)
    {
        auto it = std::find_if(m_entities.begin(), m_entities.end(),
                               [dead](const std::unique_ptr<Entity>& e) { return e.get() == dead; });
        if (it != m_entities.end()) m_entities.erase(it);
    }
    m_destroyList.clear();
}

} // namespace boil2d
