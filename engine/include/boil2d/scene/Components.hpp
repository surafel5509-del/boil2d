////////////////////////////////////////////////////////////
// boil2d — Components
// Component-based entities: Transform (with render
// interpolation), Sprite, Animator, PhysicsBody, particle
// emitters and user Behaviors.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_SCENE_COMPONENTS_HPP
#define BOIL2D_SCENE_COMPONENTS_HPP

#include <boil2d/core/Math.hpp>
#include <boil2d/graphics/Animation.hpp>
#include <boil2d/graphics/Particles.hpp>
#include <boil2d/physics/Physics.hpp>

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Sprite.hpp>

#include <memory>
#include <string>
#include <typeindex>
#include <unordered_map>

namespace boil2d
{

class Entity;
class Scene;

// ------------------------------------------------------------------ base
class Component
{
public:
    virtual ~Component() = default;

    Entity* owner = nullptr;
    bool enabled = true;

    virtual void onAttach() {}
    virtual void update(float dt) { (void)dt; }
    virtual void render(sf::RenderTarget& target, double alpha) { (void)target; (void)alpha; }
    virtual void onContact(const ContactInfo& info, bool began)
    {
        (void)info; (void)began;
    }
};

// ------------------------------------------------------------------ transform
/// Position/rotation/scale with previous-frame copies for interpolation.
class Transform : public Component
{
public:
    Vec2 position{0.f, 0.f};
    Vec2 prevPosition{0.f, 0.f};
    float rotation = 0.f;          // degrees
    float prevRotation = 0.f;
    Vec2 scale{1.f, 1.f};
    Vec2 prevScale{1.f, 1.f};

    void setPosition(const Vec2& p) { position = p; }
    void move(const Vec2& delta) { position += delta; }
    void setRotation(float deg) { rotation = deg; }
    void setScale(const Vec2& s) { scale = s; }

    /// Copy current → previous. Scene calls this once per fixed update.
    void snapshot()
    {
        prevPosition = position;
        prevRotation = rotation;
        prevScale = scale;
    }

    /// Immediately sync both copies (spawn/teleport).
    void snapTo(const Vec2& p)
    {
        position = prevPosition = p;
    }

    Vec2 interpolated(double alpha) const
    {
        return lerpv(prevPosition, position, static_cast<float>(alpha));
    }

    float interpolatedRotation(double alpha) const
    {
        return lerpAngle(prevRotation, rotation, static_cast<float>(alpha));
    }

    Vec2 interpolatedScale(double alpha) const
    {
        return lerpv(prevScale, scale, static_cast<float>(alpha));
    }
};

// ------------------------------------------------------------------ sprite
class SpriteComponent : public Component
{
public:
    sf::Sprite sprite;
    int z = 0;                     // draw order (higher = later)
    bool visible = true;

    void setTexture(sf::Texture& texture, bool resetRect = true)
    {
        sprite.setTexture(texture);
        if (resetRect)
            sprite.setTextureRect(sf::IntRect(0, 0,
                static_cast<int>(texture.getSize().x),
                static_cast<int>(texture.getSize().y)));
    }

    void render(sf::RenderTarget& target, double alpha) override;

    /// Manual draw at an explicit position (UI, effects).
    void drawAt(sf::RenderTarget& target, const Vec2& pos, float rotationDeg, const Vec2& scl);
};

// ------------------------------------------------------------------ animator
class AnimatorComponent : public Component
{
public:
    Animator animator;

    void update(float dt) override;

    /// Play by name (resets only when `restart`).
    bool play(const std::string& name, bool restart = false) { return animator.play(name, restart); }

private:
    SpriteComponent* m_sprite = nullptr; // resolved on attach
};

// ------------------------------------------------------------------ physics
class PhysicsComponent : public Component
{
public:
    ~PhysicsComponent() override;

    /// Create the body through the scene's physics world.
    /// `circle` = true creates a circle shape instead of a box.
    void init(Scene& scene, const BodyDef2& def, bool circle = false);

    b2Body* body() const { return m_body; }

    /// Read back body transform into the entity Transform (scene does this).
    void syncFromPhysics();

    /// Write entity Transform into the body (teleport).
    void syncToPhysics();

    void setVelocity(const Vec2& pixelsPerSecond);
    Vec2 velocity() const;
    void applyImpulse(const Vec2& pixelsPerSecondChange);
    void setGravityScale(float scale);
    void setSensor(bool sensor);
    bool onGroundProbe(float tolerancePixels = 6.f) const; // downward raycast helper

private:
    b2Body* m_body = nullptr;
    PhysicsWorld* m_world = nullptr;
};

// ------------------------------------------------------------------ particles
class ParticleEmitterComponent : public Component
{
public:
    ParticleConfig config;
    bool autoEmit = false;        // continuous emission at config.emissionRate

    void init(Scene& scene);
    void burst(int count);
    void update(float dt) override;
    void render(sf::RenderTarget& target, double alpha) override { (void)target; (void)alpha; }

private:
    ParticleSystem* m_system = nullptr;
    EmitterHandle m_handle;
    bool m_attached = false;
};

// ------------------------------------------------------------------ behavior
/// Game logic hook. Subclass and override what you need.
class Behavior : public Component
{
public:
    void update(float dt) final { if (enabled) onUpdate(dt); }
    void render(sf::RenderTarget& target, double alpha) final
    {
        if (enabled) onRender(target, alpha);
    }
    void onContact(const ContactInfo& info, bool began) final
    {
        if (enabled) onCollision(info, began);
    }

    virtual void onUpdate(float dt) { (void)dt; }
    virtual void onRender(sf::RenderTarget& target, double alpha)
    {
        (void)target; (void)alpha;
    }
    virtual void onCollision(const ContactInfo& info, bool began)
    {
        (void)info; (void)began;
    }
};

// ------------------------------------------------------------------ entity
using EntityId = std::uint64_t;

class Entity
{
public:
    EntityId id = 0;
    std::string tag;
    bool active = true;

    template <typename T, typename... Args>
    T& add(Args&&... args)
    {
        auto component = std::make_unique<T>(std::forward<Args>(args)...);
        T& ref = *component;
        component->owner = this;
        m_components.push_back(std::move(component));
        m_byType[std::type_index(typeid(T))] = m_components.back().get();
        ref.onAttach();
        return ref;
    }

    template <typename T>
    T* get()
    {
        auto it = m_byType.find(std::type_index(typeid(T)));
        return it == m_byType.end() ? nullptr : static_cast<T*>(it->second);
    }

    template <typename T>
    T* get() const
    {
        auto it = m_byType.find(std::type_index(typeid(T)));
        return it == m_byType.end() ? nullptr : static_cast<T*>(it->second);
    }

    template <typename T>
    bool has() const { return m_byType.count(std::type_index(typeid(T))) > 0; }

    /// Attach finished before first update.
    std::vector<std::unique_ptr<Component>>& components() { return m_components; }

    bool destroyed = false;

private:
    std::vector<std::unique_ptr<Component>> m_components;
    std::unordered_map<std::type_index, Component*> m_byType;
};

} // namespace boil2d

#endif // BOIL2D_SCENE_COMPONENTS_HPP
