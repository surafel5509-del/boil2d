#include <boil2d/graphics/DebugDraw.hpp>

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/VertexArray.hpp>

namespace boil2d
{

DebugDraw::DebugDraw()
{
    SetFlags(e_shapeBit | e_jointBit | e_centerOfMassBit);
}

void DebugDraw::drawWorld(b2World& world, sf::RenderTarget& target)
{
    m_target = &target;
    world.DebugDraw();
    m_target = nullptr;
}

void DebugDraw::setShowShapes(bool on)
{
    on ? SetFlags(GetFlags() | e_shapeBit) : ClearFlags(e_shapeBit);
}

void DebugDraw::setShowJoints(bool on)
{
    on ? SetFlags(GetFlags() | e_jointBit) : ClearFlags(e_jointBit);
}

void DebugDraw::setShowAABBs(bool on)
{
    on ? SetFlags(GetFlags() | e_aabbBit) : ClearFlags(e_aabbBit);
}

void DebugDraw::setShowContacts(bool on)
{
    on ? SetFlags(GetFlags() | e_pairBit) : ClearFlags(e_pairBit);
}

void DebugDraw::setShowCenterOfMass(bool on)
{
    on ? SetFlags(GetFlags() | e_centerOfMassBit) : ClearFlags(e_centerOfMassBit);
}

sf::Color DebugDraw::toColor(const b2Color& c, sf::Uint8 alpha) const
{
    return sf::Color(static_cast<sf::Uint8>(c.r * 255.f),
                     static_cast<sf::Uint8>(c.g * 255.f),
                     static_cast<sf::Uint8>(c.b * 255.f),
                     alpha);
}

void DebugDraw::DrawPolygon(const b2Vec2* vertices, int32 vertexCount, const b2Color& color)
{
    if (!m_target) return;
    sf::VertexArray va(sf::LinesStrip, static_cast<std::size_t>(vertexCount) + 1);
    for (int32 i = 0; i < vertexCount; ++i)
        va[static_cast<std::size_t>(i)] = sf::Vertex(sf::Vector2f(vertices[i].x, vertices[i].y), toColor(color, 180));
    va[static_cast<std::size_t>(vertexCount)] =
        sf::Vertex(sf::Vector2f(vertices[0].x, vertices[0].y), toColor(color, 180));
    m_target->draw(va);
}

void DebugDraw::DrawSolidPolygon(const b2Vec2* vertices, int32 vertexCount, const b2Color& color)
{
    if (!m_target) return;

    // Translucent fill
    sf::VertexArray fill(sf::TrianglesFan, static_cast<std::size_t>(vertexCount));
    for (int32 i = 0; i < vertexCount; ++i)
        fill[static_cast<std::size_t>(i)] =
            sf::Vertex(sf::Vector2f(vertices[i].x, vertices[i].y), toColor(color, 70));
    m_target->draw(fill);

    // Outline
    DrawPolygon(vertices, vertexCount, color);
}

void DebugDraw::DrawCircle(const b2Vec2& center, float radius, const b2Color& color)
{
    if (!m_target) return;

    const int segments = 24;
    sf::VertexArray va(sf::LinesStrip, segments + 1);
    for (int i = 0; i <= segments; ++i)
    {
        const float angle = static_cast<float>(i) / segments * 2.f * 3.14159265f;
        va[static_cast<std::size_t>(i)] = sf::Vertex(
            sf::Vector2f(center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius),
            toColor(color, 180));
    }
    m_target->draw(va);
}

void DebugDraw::DrawSolidCircle(const b2Vec2& center, float radius, const b2Vec2& axis, const b2Color& color)
{
    if (!m_target) return;

    const int segments = 24;
    sf::VertexArray fill(sf::TrianglesFan, segments + 2);
    fill[0] = sf::Vertex(sf::Vector2f(center.x, center.y), toColor(color, 60));
    for (int i = 0; i <= segments; ++i)
    {
        const float angle = static_cast<float>(i) / segments * 2.f * 3.14159265f;
        fill[static_cast<std::size_t>(i) + 1] = sf::Vertex(
            sf::Vector2f(center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius),
            toColor(color, 60));
    }
    m_target->draw(fill);

    DrawCircle(center, radius, color);

    // axis indicator
    DrawSegment(center, b2Vec2(center.x + axis.x * radius, center.y + axis.y * radius), color);
}

void DebugDraw::DrawSegment(const b2Vec2& p1, const b2Vec2& p2, const b2Color& color)
{
    if (!m_target) return;
    sf::VertexArray va(sf::Lines, 2);
    va[0] = sf::Vertex(sf::Vector2f(p1.x, p1.y), toColor(color, 200));
    va[1] = sf::Vertex(sf::Vector2f(p2.x, p2.y), toColor(color, 200));
    m_target->draw(va);
}

void DebugDraw::DrawTransform(const b2Transform& xf)
{
    const float axisScale = 0.4f;
    DrawSegment(xf.p, b2Vec2(xf.p.x + xf.q.GetXAxis().x * axisScale,
                             xf.p.y + xf.q.GetXAxis().y * axisScale),
                b2Color(1.f, 0.f, 0.f));
    DrawSegment(xf.p, b2Vec2(xf.p.x + xf.q.GetYAxis().x * axisScale,
                             xf.p.y + xf.q.GetYAxis().y * axisScale),
                b2Color(0.f, 1.f, 0.f));
}

void DebugDraw::DrawPoint(const b2Vec2& p, float size, const b2Color& color)
{
    if (!m_target) return;
    sf::CircleShape dot(size);
    dot.setOrigin(size, size);
    dot.setPosition(p.x, p.y);
    dot.setFillColor(toColor(color, 220));
    m_target->draw(dot);
}

} // namespace boil2d
