#include <boil2d/core/Config.hpp>
#include <boil2d/core/File.hpp>
#include <boil2d/core/Logger.hpp>

#include <fstream>
#include <sstream>
#include <vector>

namespace boil2d
{

namespace
{
std::vector<std::string> splitPath(const std::string& key)
{
    std::vector<std::string> parts;
    std::stringstream ss(key);
    std::string item;
    while (std::getline(ss, item, '/'))
        if (!item.empty()) parts.push_back(item);
    return parts;
}
} // namespace

bool Config::load(const std::string& path)
{
    std::string text;
    if (!readFileToString(path, text)) return false;
    return parse(text);
}

bool Config::parse(const std::string& jsonText)
{
    Json::Reader reader;
    Json::Value root;
    if (!reader.parse(jsonText, root, false))
    {
        Logger::error("Config parse error: " + reader.getFormattedErrorMessages());
        return false;
    }
    m_root = root;
    return true;
}

bool Config::save(const std::string& path) const
{
    std::ofstream file(path);
    if (!file.is_open())
    {
        Logger::warn("Config: cannot write " + path);
        return false;
    }
    Json::StyledWriter writer;
    file << writer.write(m_root);
    return true;
}

const Json::Value* Config::resolve(const std::string& key) const
{
    const Json::Value* node = &m_root;
    for (const std::string& part : splitPath(key))
    {
        if (!node->isObject() || !node->isMember(part)) return nullptr;
        node = &(*node)[part];
    }
    return node;
}

Json::Value& Config::resolveMutable(const std::string& key)
{
    Json::Value* node = &m_root;
    for (const std::string& part : splitPath(key))
        node = &(*node)[part];
    return *node;
}

bool Config::has(const std::string& key) const { return resolve(key) != nullptr; }

int Config::getInt(const std::string& key, int fallback) const
{
    const Json::Value* v = resolve(key);
    return v && v->isNumeric() ? v->asInt() : fallback;
}

float Config::getFloat(const std::string& key, float fallback) const
{
    const Json::Value* v = resolve(key);
    return v && v->isNumeric() ? v->asFloat() : fallback;
}

bool Config::getBool(const std::string& key, bool fallback) const
{
    const Json::Value* v = resolve(key);
    return v && v->isBool() ? v->asBool() : fallback;
}

std::string Config::getString(const std::string& key, const std::string& fallback) const
{
    const Json::Value* v = resolve(key);
    return v && v->isString() ? v->asString() : fallback;
}

sf::Vector2f Config::getVec2(const std::string& key, sf::Vector2f fallback) const
{
    const Json::Value* v = resolve(key);
    if (!v || !v->isArray() || v->size() < 2) return fallback;
    return sf::Vector2f((*v)[0].asFloat(), (*v)[1].asFloat());
}

void Config::setInt(const std::string& key, int value) { resolveMutable(key) = value; }
void Config::setFloat(const std::string& key, float value) { resolveMutable(key) = value; }
void Config::setBool(const std::string& key, bool value) { resolveMutable(key) = value; }
void Config::setString(const std::string& key, const std::string& value) { resolveMutable(key) = value; }

Json::Value Config::section(const std::string& key) const
{
    const Json::Value* v = resolve(key);
    return v ? *v : Json::Value(Json::objectValue);
}

} // namespace boil2d
