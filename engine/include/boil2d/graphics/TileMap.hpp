////////////////////////////////////////////////////////////
// boil2d — TileMap
// JSON tile maps with char-map or numeric layers, parallax,
// object layers (spawns/triggers) and physics generation for
// solid layers with merged collision runs.
//
// Layer example:
//   { "name": "solids", "type": "tile", "collision": true,
//     "legend": { "#": 1, "=": 2 }, "rows": ["..###...", ...] }
//   { "name": "entities", "type": "object",
//     "objects": [ {"type": "player", "x": 64, "y": 320} ] }
////////////////////////////////////////////////////////////
#ifndef BOIL2D_GRAPHICS_TILEMAP_HPP
#define BOIL2D_GRAPHICS_TILEMAP_HPP

#include <boil2d/core/Math.hpp>

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include <map>
#include <string>
#include <vector>

namespace boil2d
{

class PhysicsWorld;
class Resources;

class TileMap
{
public:
    struct Object
    {
        std::string type;
        Vec2 position{0.f, 0.f};   // top-left, pixels
        Vec2 size{0.f, 0.f};
        std::map<std::string, std::string> props;

        Vec2 center() const { return position + size * 0.5f; }
        float getFloat(const std::string& key, float fallback = 0.f) const;
        int getInt(const std::string& key, int fallback = 0) const;
        bool getBool(const std::string& key, bool fallback = false) const;
        std::string getString(const std::string& key, const std::string& fallback = "") const;
    };

    struct TileLayer
    {
        std::string name;
        int width = 0, height = 0;
        std::vector<int> data;       // row-major, 0 = empty, n>0 = tileset index n-1
        float parallax = 1.f;        // 1 = world-locked, 0 = screen-locked
        bool visible = true;
        bool collision = false;
    };

    struct ObjectLayer
    {
        std::string name;
        std::vector<Object> objects;
    };

    TileMap() = default;

    bool loadFromFile(const std::string& path, Resources& resources);
    bool loadFromString(const std::string& jsonText, Resources& resources);

    // -------------------------------------------------- queries
    int tileSize() const { return m_tileSize; }
    int width() const { return m_width; }
    int height() const { return m_height; }
    Vec2 pixelSize() const
    {
        return Vec2(static_cast<float>(m_width * m_tileSize),
                    static_cast<float>(m_height * m_tileSize));
    }

    const std::vector<TileLayer>& tileLayers() const { return m_tileLayers; }
    const std::vector<ObjectLayer>& objectLayers() const { return m_objectLayers; }

    std::vector<Object> objectsOfType(const std::string& type) const;
    /// Tile value at pixel coordinates on a named layer (0 = empty / off-map).
    int tileAt(const std::string& layerName, float worldX, float worldY) const;
    int tileAtGrid(const std::string& layerName, int tx, int ty) const;

    void setLayerVisible(const std::string& layerName, bool visible);

    // -------------------------------------------------- integration
    /// Create static Box2D bodies for every layer flagged "collision".
    void buildPhysics(PhysicsWorld& physics) const;

    /// Draw all visible tile layers. `cameraCenter` drives parallax.
    void draw(sf::RenderTarget& target, const Vec2& cameraCenter,
              sf::RenderStates states = sf::RenderStates::Default) const;

private:
    void buildVertices(Resources& resources);
    void buildLayerVertices(const TileLayer& layer, sf::VertexArray& out, Resources& resources);

    int m_tileSize = 32;
    int m_width = 0;
    int m_height = 0;

    std::string m_tilesetTexture;
    sf::Texture* m_tilesetTex = nullptr;
    int m_tilesetColumns = 1;
    int m_tilesetCount = 0;
    int m_tilesetMargin = 0;
    int m_tilesetSpacing = 0;

    std::vector<TileLayer> m_tileLayers;
    std::vector<ObjectLayer> m_objectLayers;
    std::vector<sf::VertexArray> m_layerVertices; // parallel to m_tileLayers
};

} // namespace boil2d

#endif // BOIL2D_GRAPHICS_TILEMAP_HPP
