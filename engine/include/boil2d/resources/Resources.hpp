////////////////////////////////////////////////////////////
// boil2d — Resources
// Typed asset cache. All loads go through SFML streams so the
// same paths resolve on desktop and inside an Android APK.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_CORE_RESOURCES_HPP
#define BOIL2D_CORE_RESOURCES_HPP

#include <SFML/Audio/SoundBuffer.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Texture.hpp>

#include <map>
#include <memory>
#include <string>

namespace boil2d
{

class Resources
{
public:
    Resources() = default;
    Resources(const Resources&) = delete;
    Resources& operator=(const Resources&) = delete;

    /// Optional prefix applied to every path ("resource/" etc.).
    void setBasePath(const std::string& base) { m_basePath = base; }
    const std::string& basePath() const { return m_basePath; }

    /// Resolve a logical path against the base path.
    std::string resolve(const std::string& path) const;

    /// Texture cache. Options apply on first load for a given path.
    sf::Texture& texture(const std::string& path, bool smooth = false, bool repeated = false);

    /// Raw texture creation (used for procedurally generated art).
    /// Takes ownership of the image data through a loaded texture.
    sf::Texture& embedTexture(const std::string& key, const sf::Image& image, bool smooth = false);

    /// Raw sound buffer creation (procedural audio).
    sf::SoundBuffer& embedSoundBuffer(const std::string& key, const sf::SoundBuffer& buffer);

    sf::Font& font(const std::string& path);
    sf::SoundBuffer& soundBuffer(const std::string& path);

    bool hasTexture(const std::string& key) const;
    void preloadTexture(const std::string& path, bool smooth = false, bool repeated = false);

    /// Drop all cached assets (e.g. on scene teardown).
    void clear();

    std::size_t textureCount() const { return m_textures.size(); }

private:
    std::string m_basePath;

    std::map<std::string, std::unique_ptr<sf::Texture>> m_textures;
    std::map<std::string, std::unique_ptr<sf::Font>> m_fonts;
    std::map<std::string, std::unique_ptr<sf::SoundBuffer>> m_sounds;

    // Fallbacks so a missing asset never crashes rendering.
    sf::Texture m_fallbackTexture;
    sf::Font m_fallbackFont;
    sf::SoundBuffer m_fallbackSound;

    void ensureFallbacks();
};

} // namespace boil2d

#endif // BOIL2D_CORE_RESOURCES_HPP
