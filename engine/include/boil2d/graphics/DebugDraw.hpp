////////////////////////////////////////////////////////////
// boil2d — DebugDraw
// Full b2Draw implementation: renders Box2D shapes, joints
// and contacts with per-category toggles and translucency.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_GRAPHICS_DEBUGDRAW_HPP
#define BOIL2D_GRAPHICS_DEBUGDRAW_HPP

#include <SFML/Graphics/RenderTarget.hpp>

#include <box2d/box2d.h>

namespace boil2d
{

class DebugDraw : public b2Draw
{
public:
    DebugDraw();

    /// Draw all registered shapes of a world through its debug flags.
    void drawWorld(b2World& world, sf::RenderTarget& target);

    // toggles (also driven by SetFlags)
    void setShowShapes(bool on);
    void setShowJoints(bool on);
    void setShowAABBs(bool on);
    void setShowContacts(bool on);
    void setShowCenterOfMass(bool on);

    // b2Draw interface
    void DrawPolygon(const b2Vec2* vertices, int32 vertexCount, const b2Color& color) override;
    void DrawSolidPolygon(const b2Vec2* vertices, int32 vertexCount, const b2Color& color) override;
    void DrawCircle(const b2Vec2& center, float radius, const b2Color& color) override;
    void DrawSolidCircle(const b2Vec2& center, float radius, const b2Vec2& axis, const b2Color& color) override;
    void DrawSegment(const b2Vec2& p1, const b2Vec2& p2, const b2Color& color) override;
    void DrawTransform(const b2Transform& xf) override;
    void DrawPoint(const b2Vec2& p, float size, const b2Color& color) override;

private:
    sf::RenderTarget* m_target = nullptr;
    sf::Color toColor(const b2Color& c, sf::Uint8 alpha = 255) const;
};

} // namespace boil2d

#endif // BOIL2D_GRAPHICS_DEBUGDRAW_HPP
