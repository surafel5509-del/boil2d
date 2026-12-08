////////////////////////////////////////////////////////////
// boil2d — Math
// Vector/rect helpers, interpolation, easing and a small
// seeded random utility used across the engine.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_CORE_MATH_HPP
#define BOIL2D_CORE_MATH_HPP

#include <SFML/System/Vector2.hpp>
#include <SFML/Graphics/Rect.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>

namespace boil2d
{

// ------------------------------------------------------------------ types
using Vec2  = sf::Vector2f;
using Vec2i = sf::Vector2i;
using Rect  = sf::FloatRect;
using Recti = sf::IntRect;

constexpr float PI = 3.14159265358979323846f;

// ------------------------------------------------------------------ scalars
template <typename T>
inline T clamp(T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }

inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

inline float inverseLerp(float a, float b, float v)
{
    if (std::fabs(b - a) < 1e-9f) return 0.f;
    return (v - a) / (b - a);
}

inline float remap(float v, float inMin, float inMax, float outMin, float outMax)
{
    return lerpf(outMin, outMax, inverseLerp(inMin, inMax, v));
}

inline float signf(float v) { return v < 0.f ? -1.f : (v > 0.f ? 1.f : 0.f); }

inline float degToRad(float d) { return d * (PI / 180.f); }
inline float radToDeg(float r) { return r * (180.f / PI); }

/// Move `current` toward `target` by at most `maxDelta`.
inline float approach(float current, float target, float maxDelta)
{
    const float d = target - current;
    if (std::fabs(d) <= maxDelta) return target;
    return current + signf(d) * maxDelta;
}

// ------------------------------------------------------------------ easing (t in [0,1])
namespace ease
{
inline float linear(float t) { return t; }
inline float inQuad(float t)  { return t * t; }
inline float outQuad(float t) { return t * (2.f - t); }
inline float inOutQuad(float t) { return t < 0.5f ? 2.f * t * t : -1.f + (4.f - 2.f * t) * t; }
inline float inCubic(float t) { return t * t * t; }
inline float outCubic(float t) { float f = t - 1.f; return f * f * f + 1.f; }
inline float inOutCubic(float t) { return t < 0.5f ? 4.f * t * t * t : (t - 1.f) * (2.f * t - 2.f) * (2.f * t - 2.f) + 1.f; }
inline float outBack(float t)
{
    const float c1 = 1.70158f, c3 = c1 + 1.f;
    float u = t - 1.f;
    return 1.f + c3 * u * u * u + c1 * u * u;
}
inline float outElastic(float t)
{
    if (t <= 0.f) return 0.f;
    if (t >= 1.f) return 1.f;
    const float c4 = (2.f * PI) / 3.f;
    return std::pow(2.f, -10.f * t) * std::sin((t * 10.f - 0.75f) * c4) + 1.f;
}
inline float outBounce(float t)
{
    const float n1 = 7.5625f, d1 = 2.75f;
    if (t < 1.f / d1) return n1 * t * t;
    if (t < 2.f / d1) { t -= 1.5f / d1; return n1 * t * t + 0.75f; }
    if (t < 2.5f / d1) { t -= 2.25f / d1; return n1 * t * t + 0.9375f; }
    t -= 2.625f / d1;
    return n1 * t * t + 0.984375f;
}
} // namespace ease

// ------------------------------------------------------------------ vectors
inline float length(const Vec2& v) { return std::sqrt(v.x * v.x + v.y * v.y); }
inline float lengthSquared(const Vec2& v) { return v.x * v.x + v.y * v.y; }
inline float dot(const Vec2& a, const Vec2& b) { return a.x * b.x + a.y * b.y; }

inline Vec2 normalized(const Vec2& v)
{
    const float len = length(v);
    if (len < 1e-9f) return Vec2(0.f, 0.f);
    return Vec2(v.x / len, v.y / len);
}

inline Vec2 lerpv(const Vec2& a, const Vec2& b, float t) { return Vec2(lerpf(a.x, b.x, t), lerpf(a.y, b.y, t)); }

/// Shortest-path angle interpolation in degrees.
inline float lerpAngle(float a, float b, float t)
{
    float diff = std::fmod(b - a + 540.f, 360.f) - 180.f;
    return a + diff * t;
}

/// Distance from point `p` to segment [a,b].
inline float distanceToSegment(const Vec2& p, const Vec2& a, const Vec2& b)
{
    const Vec2 ab = b - a;
    const float t = clamp(dot(p - a, ab) / std::max(lengthSquared(ab), 1e-9f), 0.f, 1.f);
    return length(p - (a + ab * t));
}

inline bool pointInRect(const Vec2& p, const Rect& r)
{
    return p.x >= r.left && p.x < r.left + r.width &&
           p.y >= r.top  && p.y < r.top + r.height;
}

// ------------------------------------------------------------------ random
/// Small deterministic random helper. Not thread safe.
class Random
{
public:
    explicit Random(std::uint32_t seed = 0xC0FFEEu) : m_engine(seed) {}

    void seed(std::uint32_t s) { m_engine.seed(s); }

    /// Uniform float in [lo, hi).
    float range(float lo, float hi)
    {
        std::uniform_real_distribution<float> d(lo, hi);
        return d(m_engine);
    }

    /// Uniform int in [lo, hi].
    int range(int lo, int hi)
    {
        std::uniform_int_distribution<int> d(lo, hi);
        return d(m_engine);
    }

    bool chance(float probability) { return range(0.f, 1.f) < probability; }

    Vec2 insideDisc(float radius)
    {
        const float angle = range(0.f, 2.f * PI);
        const float r = radius * std::sqrt(range(0.f, 1.f));
        return Vec2(std::cos(angle) * r, std::sin(angle) * r);
    }

    Vec2 onCircle(float radius)
    {
        const float angle = range(0.f, 2.f * PI);
        return Vec2(std::cos(angle) * radius, std::sin(angle) * radius);
    }

    /// Unit vector inside a cone centered on `angleDeg` with `spreadDeg` total width.
    Vec2 inCone(float angleDeg, float spreadDeg)
    {
        const float a = degToRad(angleDeg + range(-spreadDeg * 0.5f, spreadDeg * 0.5f));
        return Vec2(std::cos(a), std::sin(a));
    }

private:
    std::mt19937 m_engine;
};

/// Shared engine-wide random source (seeded from config when available).
inline Random& rng()
{
    static Random instance;
    return instance;
}

} // namespace boil2d

#endif // BOIL2D_CORE_MATH_HPP
