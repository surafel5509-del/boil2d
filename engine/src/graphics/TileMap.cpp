#include <boil2d/graphics/TileMap.hpp>
#include <boil2d/core/File.hpp>
#include <boil2d/core/Logger.hpp>
#include <boil2d/physics/Physics.hpp>
#include <boil2d/resources/Resources.hpp>

#include <json/json.h>

#include <sstream>

namespace boil2d
{

// ------------------------------------------------------------------ Object
float TileMap::Object::getFloat(const std::string& key, float fallback) const
{
    auto it = props.find(key);
    if (it == props.end()) return fallback;
    try { return std::stof(it->second); } catch (...) { return fallback; }
}

int TileMap::Object::getInt(const std::string& key, int fallback) const
{
    auto it = props.find(key);
    if (it == props.end()) return fallback;
    try { return std::stoi(it->second); } catch (...) { return fallback; }
}

bool TileMap::Object::getBool(const std::string& key, bool fallback) const
{
    auto it = props.find(key);
    if (it == props.end()) return fallback;
    return it->second == "true" || it->second == "1" || it->second == "yes";
}

std::string TileMap::Object::getString(const std::string& key, const std::string& fallback) const
{
    auto it = props.find(key);
    return it == props.end() ? fallback : it->second;
}

// ------------------------------------------------------------------ loading
bool TileMap::loadFromFile(const std::string& path, Resources& resources)
{
    std::string text;
    if (!readFileToString(path, text)) return false;
    return loadFromString(text, resources);
}

bool TileMap::loadFromString(const std::string& jsonText, Resources& resources)
{
    Json::Reader reader;
    Json::Value root;
    if (!reader.parse(jsonText, root, false))
    {
        Logger::error("TileMap parse error: " + reader.getFormattedErrorMessages());
        return false;
    }

    m_tileSize = root.get("tile_size", 32).asInt();
    m_tileLayers.clear();
    m_objectLayers.clear();
    m_layerVertices.clear();

    const Json::Value& tileset = root["tileset"];
    m_tilesetTexture = tileset.get("texture", "").asString();
    m_tilesetColumns = std::max(1, tileset.get("columns", 1).asInt());
    m_tilesetCount = tileset.get("tile_count", 0).asInt();
    m_tilesetMargin = tileset.get("margin", 0).asInt();
    m_tilesetSpacing = tileset.get("spacing", 0).asInt();

    const Json::Value& layers = root["layers"];
    if (!layers.isArray())
    {
        Logger::error("TileMap: missing layers array");
        return false;
    }

    for (Json::ArrayIndex i = 0; i < layers.size(); ++i)
    {
        const Json::Value& layerNode = layers[i];
        const std::string type = layerNode.get("type", "tile").asString();

        if (type == "tile")
        {
            TileLayer layer;
            layer.name = layerNode.get("name", "layer").asString();
            layer.parallax = layerNode.get("parallax", 1.0f).asFloat();
            layer.visible = layerNode.get("visible", true).asBool();
            layer.collision = layerNode.get("collision", false).asBool();

            const Json::Value& rows = layerNode["rows"];
            const Json::Value& data = layerNode["data"];
            Json::Value legend = layerNode["legend"];

            if (rows.isArray() && rows.size() > 0)
            {
                layer.height = static_cast<int>(rows.size());
                layer.width = static_cast<int>(rows[0].asString().size());
                layer.data.assign(static_cast<std::size_t>(layer.width * layer.height), 0);

                for (int y = 0; y < layer.height; ++y)
                {
                    const std::string row = rows[static_cast<Json::ArrayIndex>(y)].asString();
                    for (int x = 0; x < layer.width && x < static_cast<int>(row.size()); ++x)
                    {
                        const std::string key(1, row[static_cast<std::size_t>(x)]);
                        if (legend.isMember(key))
                            layer.data[static_cast<std::size_t>(y * layer.width + x)] =
                                legend[key].asInt();
                    }
                }
            }
            else if (data.isArray())
            {
                layer.width = layerNode.get("width", m_width).asInt();
                layer.height = layerNode.get("height",
                                             layer.width > 0 ? static_cast<int>(data.size()) / layer.width : 0).asInt();
                layer.data.resize(data.size());
                for (Json::ArrayIndex j = 0; j < data.size(); ++j)
                    layer.data[j] = data[j].asInt();
            }
            else
            {
                Logger::warn("TileMap layer '" + layer.name + "' has no rows/data");
                continue;
            }

            m_width = std::max(m_width, layer.width);
            m_height = std::max(m_height, layer.height);
            m_tileLayers.push_back(std::move(layer));
        }
        else if (type == "object")
        {
            ObjectLayer layer;
            layer.name = layerNode.get("name", "objects").asString();

            const Json::Value& objects = layerNode["objects"];
            for (Json::ArrayIndex j = 0; j < objects.size(); ++j)
            {
                const Json::Value& o = objects[j];
                Object obj;
                obj.type = o.get("type", "object").asString();
                obj.position = Vec2(o.get("x", 0.f).asFloat(), o.get("y", 0.f).asFloat());
                obj.size = Vec2(o.get("w", 0.f).asFloat(), o.get("h", 0.f).asFloat());

                const Json::Value& props = o["props"];
                if (props.isObject())
                    for (const std::string& key : props.getMemberNames())
                    {
                        const Json::Value& v = props[key];
                        if (v.isString()) obj.props[key] = v.asString();
                        else if (v.isBool()) obj.props[key] = v.asBool() ? "true" : "false";
                        else if (v.isNumeric())
                        {
                            std::ostringstream ss;
                            ss << v.asDouble();
                            obj.props[key] = ss.str();
                        }
                    }
                layer.objects.push_back(std::move(obj));
            }
            m_objectLayers.push_back(std::move(layer));
        }
    }

    buildVertices(resources);
    Logger::info("TileMap loaded: " + std::to_string(m_width) + "x" + std::to_string(m_height) +
                 ", " + std::to_string(m_tileLayers.size()) + " tile layers, " +
                 std::to_string(m_objectLayers.size()) + " object layers");
    return true;
}

// ------------------------------------------------------------------ vertices
void TileMap::buildLayerVertices(const TileLayer& layer, sf::VertexArray& out, Resources& resources)
{
    out.setPrimitiveType(sf::Quads);

    if (m_tilesetTexture.empty())
    {
        Logger::warn("TileMap: no tileset texture configured");
        return;
    }
    sf::Texture& texture = resources.texture(m_tilesetTexture);
    (void)texture; // texture bound at draw time via layer index → texture kept per map

    const float ts = static_cast<float>(m_tileSize);

    for (int y = 0; y < layer.height; ++y)
    {
        for (int x = 0; x < layer.width; ++x)
        {
            const int tile = layer.data[static_cast<std::size_t>(y * layer.width + x)];
            if (tile <= 0) continue;

            const int index = tile - 1;
            if (m_tilesetCount > 0 && index >= m_tilesetCount) continue;

            const int col = index % m_tilesetColumns;
            const int row = index / m_tilesetColumns;

            const float tu = static_cast<float>(m_tilesetMargin + col * (m_tileSize + m_tilesetSpacing));
            const float tv = static_cast<float>(m_tilesetMargin + row * (m_tileSize + m_tilesetSpacing));

            const float px = static_cast<float>(x) * ts;
            const float py = static_cast<float>(y) * ts;

            out.append(sf::Vertex(sf::Vector2f(px, py), sf::Vector2f(tu, tv)));
            out.append(sf::Vertex(sf::Vector2f(px + ts, py), sf::Vector2f(tu + ts, tv)));
            out.append(sf::Vertex(sf::Vector2f(px + ts, py + ts), sf::Vector2f(tu + ts, tv + ts)));
            out.append(sf::Vertex(sf::Vector2f(px, py + ts), sf::Vector2f(tu, tv + ts)));
        }
    }
}

void TileMap::buildVertices(Resources& resources)
{
    m_tilesetTex = m_tilesetTexture.empty() ? nullptr : &resources.texture(m_tilesetTexture);
    m_layerVertices.clear();
    m_layerVertices.resize(m_tileLayers.size());
    for (std::size_t i = 0; i < m_tileLayers.size(); ++i)
        buildLayerVertices(m_tileLayers[i], m_layerVertices[i], resources);
}

// ------------------------------------------------------------------ queries
std::vector<TileMap::Object> TileMap::objectsOfType(const std::string& type) const
{
    std::vector<Object> out;
    for (const ObjectLayer& layer : m_objectLayers)
        for (const Object& o : layer.objects)
            if (o.type == type) out.push_back(o);
    return out;
}

int TileMap::tileAtGrid(const std::string& layerName, int tx, int ty) const
{
    for (const TileLayer& layer : m_tileLayers)
    {
        if (layer.name != layerName) continue;
        if (tx < 0 || ty < 0 || tx >= layer.width || ty >= layer.height) return 0;
        return layer.data[static_cast<std::size_t>(ty * layer.width + tx)];
    }
    return 0;
}

int TileMap::tileAt(const std::string& layerName, float worldX, float worldY) const
{
    const int tx = static_cast<int>(worldX / static_cast<float>(m_tileSize));
    const int ty = static_cast<int>(worldY / static_cast<float>(m_tileSize));
    return tileAtGrid(layerName, tx, ty);
}

void TileMap::setLayerVisible(const std::string& layerName, bool visible)
{
    for (TileLayer& layer : m_tileLayers)
        if (layer.name == layerName) layer.visible = visible;
}

// ------------------------------------------------------------------ physics
void TileMap::buildPhysics(PhysicsWorld& physics) const
{
    const float ts = static_cast<float>(m_tileSize);

    for (const TileLayer& layer : m_tileLayers)
    {
        if (!layer.collision) continue;

        for (int y = 0; y < layer.height; ++y)
        {
            int runStart = -1;
            for (int x = 0; x <= layer.width; ++x)
            {
                const bool solid = x < layer.width &&
                                   layer.data[static_cast<std::size_t>(y * layer.width + x)] > 0;

                if (solid && runStart < 0)
                    runStart = x;

                if (!solid && runStart >= 0)
                {
                    // Emit one static body for the horizontal run.
                    BodyDef2 def;
                    def.type = BodyType::Static;
                    const float runWidth = static_cast<float>(x - runStart) * ts;
                    def.boxSize = Vec2(runWidth, ts);
                    def.position = Vec2(static_cast<float>(runStart) * ts + runWidth * 0.5f,
                                        static_cast<float>(y) * ts + ts * 0.5f);
                    def.friction = 0.6f;
                    physics.createBox(def);
                    runStart = -1;
                }
            }
        }
    }
}

// ------------------------------------------------------------------ drawing
void TileMap::draw(sf::RenderTarget& target, const Vec2& cameraCenter, sf::RenderStates states) const
{
    if (!m_tilesetTex) return;

    for (std::size_t i = 0; i < m_tileLayers.size(); ++i)
    {
        const TileLayer& layer = m_tileLayers[i];
        if (!layer.visible || m_layerVertices[i].getVertexCount() == 0) continue;

        sf::RenderStates local = states;
        local.texture = m_tilesetTex;
        // Parallax: translate the layer opposite to camera motion scaled by (1 - parallax).
        const Vec2 offset = cameraCenter * (1.f - layer.parallax);
        local.transform.translate(offset);
        target.draw(m_layerVertices[i], local);
    }
}

} // namespace boil2d
