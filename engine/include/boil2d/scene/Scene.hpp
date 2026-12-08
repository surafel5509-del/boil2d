////////////////////////////////////////////////////////////
// boil2d — Scene
// Owns entities, the physics world and the particle system.
// Fixed update order:
//   1. snapshot transforms (prev ← current)
//   2. non-behavior components (animators, emitters)
//   3. behaviors
//   4. physics step
//   5. physics → transform sync
// Rendering draws tilemap → sprites (z-sorted) → particles →
// behavior overlays, all with interpolation `alpha`.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_SCENE_SCENE_HPP
#define BOIL2D_SCENE_SCENE_HPP

#include <boil2d/graphics/Particles.hpp>
#include <boil2d/graphics/TileMap.hpp>
#include <boil2d/physics/Physics.hpp>
#include <boil2d/scene/Components.hpp>

#include <SFML/Window/Event.hpp>

#include <functional>
#include <memory>
#include <vector>

namespace boil2d
{

struct Context;

class Scene
{
public:
    explicit Scene(Context& context);
    virtual ~Scene();

    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    // -------------------------------------------------- entities
    Entity& createEntity(const std::string& tag = "");
    void destroyEntity(Entity& entity);          // deferred to end of update
    Entity* find(const std::string& tag);
    void forEach(const std::string& tag, const std::function<void(Entity&)>& fn);

    template <typename T>
    T* findComponent()
    {
        for (auto& e : m_entities)
            if (e->active && !e->destroyed)
                if (T* c = e->get<T>()) return c;
        return nullptr;
    }

    // -------------------------------------------------- subsystems
    PhysicsWorld& physics() { return m_physics; }
    ParticleSystem& particles() { return m_particles; }
    Context& context() { return *m_context; }

    /// Optional tilemap drawn beneath entities (also used for parallax).
    void setTileMap(std::unique_ptr<TileMap> tileMap) { m_tileMap = std::move(tileMap); }
    TileMap* tileMap() { return m_tileMap.get(); }

    /// Build static collision bodies from the tilemap's collision layers.
    void buildTilePhysics();

    /// World point that drives tilemap parallax — set it to the camera center
    /// before calling render().
    void setRenderOrigin(const Vec2& origin) { m_renderOrigin = origin; }

    // -------------------------------------------------- lifecycle
    /// Override for game-specific event handling (before entities).
    virtual void handleEvent(const sf::Event& event) { (void)event; }

    void update(float dt);
    void render(sf::RenderTarget& target, double alpha);

    void clear();

    std::size_t entityCount() const { return m_entities.size(); }

private:
    void dispatchContact(const ContactInfo& info, bool began);
    void flushDestroyed();

    Context* m_context = nullptr;
    PhysicsWorld m_physics;
    ParticleSystem m_particles;
    std::unique_ptr<TileMap> m_tileMap;

    std::vector<std::unique_ptr<Entity>> m_entities;
    std::vector<Entity*> m_destroyList;
    EntityId m_nextId = 1;
    Vec2 m_renderOrigin{0.f, 0.f};
    bool m_updating = false;
};

} // namespace boil2d

#endif // BOIL2D_SCENE_SCENE_HPP
