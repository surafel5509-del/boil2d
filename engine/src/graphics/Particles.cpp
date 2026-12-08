#include <boil2d/graphics/Particles.hpp>

#include <SFML/Graphics/RenderStates.hpp>

#include <map>
#include <utility>

namespace boil2d
{

ParticleSystem::ParticleSystem(std::size_t maxParticles)
: m_particles(maxParticles)
{
}

std::size_t ParticleSystem::findDead() const
{
    for (std::size_t i = 0; i < m_particles.size(); ++i)
        if (!m_particles[i].alive) return i;
    return m_particles.size();
}

void ParticleSystem::spawn(const ParticleConfig& c)
{
    const std::size_t idx = findDead();
    if (idx >= m_particles.size()) return; // pool exhausted

    Particle& p = m_particles[idx];
    p.position = c.position + Vec2(rng().range(-c.positionSpread.x, c.positionSpread.x),
                                   rng().range(-c.positionSpread.y, c.positionSpread.y));
    const Vec2 dir = rng().inCone(c.angleDeg, c.spreadDeg);
    const float speed = rng().range(c.speedMin, c.speedMax);
    p.velocity = dir * speed;
    p.gravity = c.gravity;
    p.drag = c.drag;
    p.maxLife = rng().range(c.lifetimeMin, c.lifetimeMax);
    p.life = p.maxLife;
    p.sizeStart = rng().range(c.sizeStartMin, c.sizeStartMax);
    p.sizeEnd = rng().range(c.sizeEndMin, c.sizeEndMax);
    p.rotation = rng().range(0.f, 360.f);
    p.rotationSpeed = rng().range(c.rotationSpeedMin, c.rotationSpeedMax);
    p.colorStart = c.colorStart;
    p.colorEnd = c.colorEnd;
    p.fadeInFraction = c.fadeInFraction;
    p.texture = c.texture;
    p.additive = c.additive;
    p.alive = true;
}

void ParticleSystem::burst(const ParticleConfig& config, int count)
{
    for (int i = 0; i < count; ++i) spawn(config);
}

EmitterHandle ParticleSystem::addEmitter(const ParticleConfig& config)
{
    Emitter e;
    e.id = m_nextEmitterId++;
    e.config = config;
    m_emitters.push_back(e);
    return {e.id};
}

void ParticleSystem::moveEmitter(EmitterHandle handle, const Vec2& position)
{
    for (Emitter& e : m_emitters)
        if (e.id == handle.id) e.config.position = position;
}

void ParticleSystem::removeEmitter(EmitterHandle handle)
{
    for (std::size_t i = 0; i < m_emitters.size(); ++i)
    {
        if (m_emitters[i].id == handle.id)
        {
            m_emitters.erase(m_emitters.begin() + static_cast<long>(i));
            return;
        }
    }
}

void ParticleSystem::clearEmitters()
{
    m_emitters.clear();
}

void ParticleSystem::update(float dt)
{
    if (dt <= 0.f) return;

    // continuous emission
    for (Emitter& e : m_emitters)
    {
        if (e.config.emissionRate <= 0.f) continue;
        e.accumulator += e.config.emissionRate * dt;
        while (e.accumulator >= 1.f)
        {
            e.accumulator -= 1.f;
            spawn(e.config);
        }
    }

    // integrate
    for (Particle& p : m_particles)
    {
        if (!p.alive) continue;

        p.life -= dt;
        if (p.life <= 0.f)
        {
            p.alive = false;
            continue;
        }

        p.velocity += p.gravity * dt;
        if (p.drag > 0.f)
        {
            const float damp = 1.f - clamp(p.drag * dt, 0.f, 1.f);
            p.velocity *= damp;
        }
        p.position += p.velocity * dt;
        p.rotation += p.rotationSpeed * dt;
    }
}

void ParticleSystem::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
    // Group quads by (texture, blend) so each group is one draw call.
    using GroupKey = std::pair<const sf::Texture*, bool>;
    std::map<GroupKey, sf::VertexArray> groups;

    for (const Particle& p : m_particles)
    {
        if (!p.alive) continue;

        const float t = 1.f - (p.life / p.maxLife); // 0 → 1 over life
        float alpha = lerpf(static_cast<float>(p.colorStart.a),
                            static_cast<float>(p.colorEnd.a), t) / 255.f;
        if (p.fadeInFraction > 0.f && t < p.fadeInFraction)
            alpha *= t / p.fadeInFraction;

        const sf::Color color(
            static_cast<sf::Uint8>(lerpf(static_cast<float>(p.colorStart.r), static_cast<float>(p.colorEnd.r), t)),
            static_cast<sf::Uint8>(lerpf(static_cast<float>(p.colorStart.g), static_cast<float>(p.colorEnd.g), t)),
            static_cast<sf::Uint8>(lerpf(static_cast<float>(p.colorStart.b), static_cast<float>(p.colorEnd.b), t)),
            static_cast<sf::Uint8>(clamp(alpha, 0.f, 1.f) * 255.f));

        const float size = lerpf(p.sizeStart, p.sizeEnd, t);
        const float half = size * 0.5f;
        const float rad = degToRad(p.rotation);
        const float c = std::cos(rad), s = std::sin(rad);
        const Vec2 x(half * c, half * s);
        const Vec2 y(-half * s, half * c);

        sf::VertexArray& va = groups[GroupKey(p.texture, p.additive)];
        if (va.getPrimitiveType() == sf::Points) va.setPrimitiveType(sf::Quads);

        const sf::Vector2f corners[4] = {
            p.position - x - y, p.position + x - y,
            p.position + x + y, p.position - x + y};

        for (int i = 0; i < 4; ++i)
        {
            sf::Vertex v(corners[i], color);
            if (p.texture)
            {
                const sf::Vector2u ts = p.texture->getSize();
                static const float uv[4][2] = {{0.f, 0.f}, {1.f, 0.f}, {1.f, 1.f}, {0.f, 1.f}};
                v.texCoords = sf::Vector2f(uv[i][0] * static_cast<float>(ts.x),
                                           uv[i][1] * static_cast<float>(ts.y));
            }
            va.append(v);
        }
    }

    for (const auto& kv : groups)
    {
        sf::RenderStates local = states;
        local.texture = kv.first.first;
        local.blendMode = kv.first.second ? sf::BlendAdd : sf::BlendAlpha;
        target.draw(kv.second, local);
    }
}

void ParticleSystem::clear()
{
    for (Particle& p : m_particles) p.alive = false;
    m_emitters.clear();
}

std::size_t ParticleSystem::aliveCount() const
{
    std::size_t n = 0;
    for (const Particle& p : m_particles) if (p.alive) ++n;
    return n;
}

} // namespace boil2d
