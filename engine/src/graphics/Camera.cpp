#include <boil2d/graphics/Camera.hpp>

#include <cmath>

namespace boil2d
{

void Camera::init(const sf::RenderWindow& window)
{
    m_view = window.getDefaultView();
    m_position = m_view.getCenter();
    m_zoom = 1.f;
}

void Camera::setCenter(const Vec2& center)
{
    m_position = center;
    clampToBounds();
}

void Camera::move(const Vec2& delta)
{
    m_position += delta;
    clampToBounds();
}

Vec2 Camera::center() const
{
    return m_position;
}

void Camera::setZoom(float zoom)
{
    m_zoom = clamp(zoom, 0.05f, 64.f);
}

void Camera::follow(const Vec2& target, float smooth, float dt)
{
    if (smooth <= 0.0001f)
        m_position = target;
    else
    {
        // Frame-rate independent exponential smoothing.
        const float t = 1.f - std::exp(-dt / smooth);
        m_position = lerpv(m_position, target, t);
    }
    clampToBounds();
}

void Camera::apply(sf::RenderWindow& window, double alpha)
{
    (void)alpha; // camera shake is time-based; world interpolation happens in sprites

    // Trauma decays over ~0.8s of shake.
    m_shakeTime += 1.f / 60.f;
    m_trauma = clamp(m_trauma - 1.25f / 60.f, 0.f, 1.f);

    const float shake = m_trauma * m_trauma;
    if (shake > 0.0001f)
    {
        const float t = m_shakeTime * 38.f;
        m_shakeOffset.x = m_shakeRandom.range(-1.f, 1.f) * 26.f * shake * std::sin(t * 0.9f);
        m_shakeOffset.y = m_shakeRandom.range(-1.f, 1.f) * 26.f * shake * std::cos(t * 1.1f);
        m_shakeRotation = m_shakeRandom.range(-1.f, 1.f) * 2.4f * shake;
    }
    else
    {
        m_shakeOffset = Vec2(0.f, 0.f);
        m_shakeRotation = 0.f;
    }

    const sf::Vector2u winSize = window.getSize();
    const float baseW = static_cast<float>(winSize.x) / m_zoom;
    const float baseH = static_cast<float>(winSize.y) / m_zoom;

    m_view.setSize(baseW, baseH);
    m_view.setCenter(m_position + m_shakeOffset);
    m_view.setRotation(m_shakeRotation);
    window.setView(m_view);
}

Vec2 Camera::worldToScreen(const Vec2& world, const sf::RenderWindow& window) const
{
    const sf::Vector2i px = window.mapCoordsToPixel(world, m_view);
    return Vec2(static_cast<float>(px.x), static_cast<float>(px.y));
}

Vec2 Camera::screenToWorld(const Vec2& screen, const sf::RenderWindow& window) const
{
    const sf::Vector2f coords = window.mapPixelToCoords(
        sf::Vector2i(static_cast<int>(screen.x), static_cast<int>(screen.y)), m_view);
    return Vec2(coords.x, coords.y);
}

Vec2 Camera::visibleSize() const
{
    return Vec2(m_view.getSize().x, m_view.getSize().y);
}

void Camera::clampToBounds()
{
    if (!m_hasBounds) return;

    const Vec2 half = visibleSize() * 0.5f;

    if (m_bounds.width > half.x * 2.f)
        m_position.x = clamp(m_position.x, m_bounds.left + half.x,
                             m_bounds.left + m_bounds.width - half.x);
    else
        m_position.x = m_bounds.left + m_bounds.width * 0.5f;

    if (m_bounds.height > half.y * 2.f)
        m_position.y = clamp(m_position.y, m_bounds.top + half.y,
                             m_bounds.top + m_bounds.height - half.y);
    else
        m_position.y = m_bounds.top + m_bounds.height * 0.5f;
}

} // namespace boil2d
