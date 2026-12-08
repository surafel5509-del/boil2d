////////////////////////////////////////////////////////////
// boil2d — Particles
// Pooled particle system with configurable emitters:
// emission rate/bursts, velocity cones, gravity, color and
// size over lifetime, additive or alpha blending.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_GRAPHICS_PARTICLES_HPP
#define BOIL2D_GRAPHICS_PARTICLES_HPP

#include <boil2d/core/Math.hpp>

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <vector>

namespace boil2d
{

/// Declarative description of a particle look/behaviour.
struct ParticleConfig
{
    // spawn
    Vec2 position{0.f, 0.f};
    Vec2 positionSpread{0.f, 0.f};      // random offset box
    float speedMin = 40.f, speedMax = 120.f;
    float angleDeg = -90.f;             // direction of the cone
    float spreadDeg = 45.f;             // total cone width
    float lifetimeMin = 0.5f, lifetimeMax = 1.2f;

    // forces
    Vec2 gravity{0.f, 0.f};
    float drag = 0.f;                   // velocity damping per second
    float rotationSpeedMin = 0.f, rotationSpeedMax = 0.f;

    // appearance
    float sizeStartMin = 6.f, sizeStartMax = 10.f;
    float sizeEndMin = 0.f, sizeEndMax = 2.f;
    sf::Color colorStart{255, 255, 255, 255};
    sf::Color colorEnd{255, 255, 255, 0};
    float fadeInFraction = 0.f;         // first N% of life fades in alpha
    const sf::Texture* texture = nullptr; // nullptr = square quad
    bool additive = false;

    // continuous emitters
    float emissionRate = 20.f;          // particles per second (0 = manual only)
};

/// A continuous emitter registered with the system. Optional handle.
struct EmitterHandle
{
    int id = -1;
    bool valid() const { return id >= 0; }
};

class ParticleSystem
{
public:
    explicit ParticleSystem(std::size_t maxParticles = 2048);

    /// One-shot burst.
    void burst(const ParticleConfig& config, int count);

    /// Continuous emitter; returns a handle used to move/stop it.
    EmitterHandle addEmitter(const ParticleConfig& config);
    void moveEmitter(EmitterHandle handle, const Vec2& position);
    void removeEmitter(EmitterHandle handle);
    void clearEmitters();

    void update(float dt);
    void draw(sf::RenderTarget& target, sf::RenderStates states = sf::RenderStates::Default) const;

    void clear();
    std::size_t aliveCount() const;
    std::size_t capacity() const { return m_particles.size(); }

private:
    struct Particle
    {
        Vec2 position, velocity;
        Vec2 gravity;
        float drag = 0.f;
        float life = 0.f, maxLife = 1.f;
        float sizeStart = 4.f, sizeEnd = 1.f;
        float rotation = 0.f, rotationSpeed = 0.f;
        sf::Color colorStart, colorEnd;
        float fadeInFraction = 0.f;
        const sf::Texture* texture = nullptr;
        bool additive = false;
        bool alive = false;
    };

    struct Emitter
    {
        int id = -1;
        ParticleConfig config;
        float accumulator = 0.f;
    };

    void spawn(const ParticleConfig& config);
    std::size_t findDead() const;

    std::vector<Particle> m_particles;
    std::vector<Emitter> m_emitters;
    int m_nextEmitterId = 0;
};

} // namespace boil2d

#endif // BOIL2D_GRAPHICS_PARTICLES_HPP
