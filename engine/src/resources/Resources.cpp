#include <boil2d/resources/Resources.hpp>
#include <boil2d/core/Logger.hpp>

namespace boil2d
{

std::string Resources::resolve(const std::string& path) const
{
    if (m_basePath.empty()) return path;
    if (!path.empty() && (path[0] == '/' || path.find(':') != std::string::npos)) return path;
    return m_basePath + path;
}

void Resources::ensureFallbacks()
{
    static bool done = false;
    if (done) return;
    done = true;

    // 32x32 checkerboard so missing textures are visible but harmless.
    sf::Image img;
    img.create(32, 32, sf::Color(255, 0, 255));
    for (unsigned int y = 0; y < 32; ++y)
        for (unsigned int x = 0; x < 32; ++x)
            if (((x / 8) + (y / 8)) % 2 == 0)
                img.setPixel(x, y, sf::Color(32, 32, 32));
    m_fallbackTexture.loadFromImage(img);

    m_fallbackFont.loadFromFile(resolve("fonts/minecraftia_8.ttf"));
}

sf::Texture& Resources::texture(const std::string& path, bool smooth, bool repeated)
{
    const std::string key = path + (smooth ? "#s" : "") + (repeated ? "#r" : "");
    auto it = m_textures.find(key);
    if (it != m_textures.end()) return *it->second;

    auto tex = std::make_unique<sf::Texture>();
    const std::string full = resolve(path);
    if (!tex->loadFromFile(full))
    {
        Logger::warn("Texture missing: " + full + " (using fallback)");
        ensureFallbacks();
        m_textures[key] = std::make_unique<sf::Texture>(m_fallbackTexture);
        return *m_textures[key];
    }
    tex->setSmooth(smooth);
    tex->setRepeated(repeated);
    m_textures[key] = std::move(tex);
    return *m_textures[key];
}

sf::Texture& Resources::embedTexture(const std::string& key, const sf::Image& image, bool smooth)
{
    auto it = m_textures.find(key);
    if (it != m_textures.end()) return *it->second;

    auto tex = std::make_unique<sf::Texture>();
    tex->loadFromImage(image);
    tex->setSmooth(smooth);
    m_textures[key] = std::move(tex);
    return *m_textures[key];
}

sf::SoundBuffer& Resources::embedSoundBuffer(const std::string& key, const sf::SoundBuffer& buffer)
{
    auto it = m_sounds.find(key);
    if (it != m_sounds.end()) return *it->second;
    m_sounds[key] = std::make_unique<sf::SoundBuffer>(buffer);
    return *m_sounds[key];
}

sf::Font& Resources::font(const std::string& path)
{
    auto it = m_fonts.find(path);
    if (it != m_fonts.end()) return *it->second;

    auto font = std::make_unique<sf::Font>();
    const std::string full = resolve(path);
    if (!font->loadFromFile(full))
    {
        Logger::warn("Font missing: " + full + " (using fallback)");
        ensureFallbacks();
        m_fonts[path] = std::make_unique<sf::Font>(m_fallbackFont);
        return *m_fonts[path];
    }
    m_fonts[path] = std::move(font);
    return *m_fonts[path];
}

sf::SoundBuffer& Resources::soundBuffer(const std::string& path)
{
    auto it = m_sounds.find(path);
    if (it != m_sounds.end()) return *it->second;

    auto buf = std::make_unique<sf::SoundBuffer>();
    const std::string full = resolve(path);
    if (!buf->loadFromFile(full))
    {
        Logger::warn("Sound missing: " + full);
    }
    m_sounds[path] = std::move(buf);
    return *m_sounds[path];
}

bool Resources::hasTexture(const std::string& key) const
{
    return m_textures.find(key) != m_textures.end();
}

void Resources::preloadTexture(const std::string& path, bool smooth, bool repeated)
{
    texture(path, smooth, repeated);
}

void Resources::clear()
{
    m_textures.clear();
    m_fonts.clear();
    m_sounds.clear();
}

} // namespace boil2d
