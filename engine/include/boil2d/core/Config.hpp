////////////////////////////////////////////////////////////
// boil2d — Config
// JSON configuration with nested slash-separated keys and
// typed accessors that fall back to sensible defaults.
//
//   Config cfg;
//   cfg.load("config.json");
//   int w = cfg.getInt("window/width", 960);
////////////////////////////////////////////////////////////
#ifndef BOIL2D_CORE_CONFIG_HPP
#define BOIL2D_CORE_CONFIG_HPP

#include <SFML/System/Vector2.hpp>

#include <json/json.h>

#include <string>

namespace boil2d
{

class Config
{
public:
    Config() = default;

    /// Load from file / APK asset. Missing file leaves an empty root.
    bool load(const std::string& path);
    /// Parse a JSON string directly (used for tests and embedded defaults).
    bool parse(const std::string& jsonText);
    /// Serialize current data back to disk (desktop only).
    bool save(const std::string& path) const;

    bool has(const std::string& key) const;

    int         getInt(const std::string& key, int fallback = 0) const;
    float       getFloat(const std::string& key, float fallback = 0.f) const;
    bool        getBool(const std::string& key, bool fallback = false) const;
    std::string getString(const std::string& key, const std::string& fallback = "") const;
    sf::Vector2f getVec2(const std::string& key, sf::Vector2f fallback = sf::Vector2f()) const;

    /// Mutable access for building configs programmatically.
    void setInt(const std::string& key, int value);
    void setFloat(const std::string& key, float value);
    void setBool(const std::string& key, bool value);
    void setString(const std::string& key, const std::string& value);

    /// Raw sub-tree by slash path (e.g. "input/actions").
    Json::Value section(const std::string& key) const;

    const Json::Value& root() const { return m_root; }
    Json::Value& root() { return m_root; }

private:
    const Json::Value* resolve(const std::string& key) const;
    Json::Value& resolveMutable(const std::string& key);

    Json::Value m_root{Json::objectValue};
};

} // namespace boil2d

#endif // BOIL2D_CORE_CONFIG_HPP
