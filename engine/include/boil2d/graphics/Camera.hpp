////////////////////////////////////////////////////////////
// boil2d — Camera
// World view with follow smoothing, zoom, screen shake
// (trauma model), bounds clamping and coordinate conversion.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_GRAPHICS_CAMERA_HPP
#define BOIL2D_GRAPHICS_CAMERA_HPP

#include <boil2d/core/Math.hpp>

#include <SFML/Graphics/View.hpp>
#include <SFML/Graphics/RenderWindow.hpp>

namespace boil2d
{

class Camera
{
public:
    Camera() = default;

    /// Initialize from the window's default view.
    void init(const sf::RenderWindow& window);

    // -------------------------------------------------- transform
    void setCenter(const Vec2& center);
    void move(const Vec2& delta);
    Vec2 center() const;

    void setZoom(float zoom);          // 1 = default, 2 = zoomed in 2x
    float zoom() const { return m_zoom; }

    /// Keep the visible area inside `bounds` (world units).
    void setBounds(const Rect& bounds) { m_bounds = bounds; m_hasBounds = true; }
    void clearBounds() { m_hasBounds = false; }

    /// Exponential follow. `smooth` 0 = rigid, higher = lazier.
    void follow(const Vec2& target, float smooth, float dt);

    // -------------------------------------------------- shake
    /// Add trauma, 0..1. Shake intensity is trauma squared.
    void addTrauma(float amount) { m_trauma = clamp(m_trauma + amount, 0.f, 1.f); }
    float trauma() const { return m_trauma; }

    // -------------------------------------------------- rendering
    /// Call once per frame before drawing world content.
    void apply(sf::RenderWindow& window, double alpha);
    const sf::View& view() const { return m_view; }

    // -------------------------------------------------- coordinates
    Vec2 worldToScreen(const Vec2& world, const sf::RenderWindow& window) const;
    Vec2 screenToWorld(const Vec2& screen, const sf::RenderWindow& window) const;

    /// Size of the visible world area (respecting zoom).
    Vec2 visibleSize() const;

private:
    void clampToBounds();

    sf::View m_view;
    Vec2 m_position;         // logical (pre-shake) center
    float m_zoom = 1.f;
    float m_trauma = 0.f;
    float m_shakeTime = 0.f;
    Vec2 m_shakeOffset;
    float m_shakeRotation = 0.f;

    Rect m_bounds;
    bool m_hasBounds = false;

    Random m_shakeRandom{0xBEEFu};
};

} // namespace boil2d

#endif // BOIL2D_GRAPHICS_CAMERA_HPP
