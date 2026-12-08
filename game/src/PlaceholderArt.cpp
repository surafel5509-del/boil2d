#include <game/PlaceholderArt.hpp>

#include <boil2d/resources/Resources.hpp>

#include <SFML/Graphics/Image.hpp>

#include <cmath>

namespace game
{

namespace
{

sf::Image makeImage(unsigned int w, unsigned int h)
{
    sf::Image img;
    img.create(w, h, sf::Color::Transparent);
    return img;
}

void fillRect(sf::Image& img, unsigned int x, unsigned int y, unsigned int w, unsigned int h,
              sf::Color color)
{
    for (unsigned int j = y; j < y + h && j < img.getSize().y; ++j)
        for (unsigned int i = x; i < x + w && i < img.getSize().x; ++i)
            img.setPixel(i, j, color);
}

void outlineRect(sf::Image& img, unsigned int x, unsigned int y, unsigned int w, unsigned int h,
                 sf::Color color)
{
    for (unsigned int i = x; i < x + w && i < img.getSize().x; ++i)
    {
        img.setPixel(i, y, color);
        img.setPixel(i, y + h - 1, color);
    }
    for (unsigned int j = y; j < y + h && j < img.getSize().y; ++j)
    {
        img.setPixel(x, j, color);
        img.setPixel(x + w - 1, j, color);
    }
}

void pixel(sf::Image& img, unsigned int x, unsigned int y, sf::Color color)
{
    if (x < img.getSize().x && y < img.getSize().y) img.setPixel(x, y, color);
}

// ---------------------------------------------------------------- 32x32 tiles
sf::Image buildTiles()
{
    // 4 columns: 0 grass-top, 1 dirt, 2 stone, 3 metal platform
    sf::Image img = makeImage(128, 32);
    const sf::Color grassTop(72, 200, 120), grassDark(44, 140, 84);
    const sf::Color dirt(112, 76, 54), dirtDark(88, 58, 42);
    const sf::Color stone(120, 124, 140), stoneDark(92, 96, 112);
    const sf::Color metal(70, 82, 118), metalLight(110, 128, 178);

    // tile 0: grass on top of dirt
    fillRect(img, 0, 0, 32, 32, dirt);
    fillRect(img, 0, 0, 32, 8, grassTop);
    fillRect(img, 0, 8, 32, 2, grassDark);
    for (unsigned int x = 0; x < 32; x += 4) pixel(img, x + 1, 2 + (x % 8) / 4, grassDark);
    for (unsigned int i = 0; i < 26; ++i)
        pixel(img, (i * 7) % 32, 12 + (i * 11) % 18, dirtDark);

    // tile 1: dirt
    fillRect(img, 32, 0, 32, 32, dirt);
    for (unsigned int i = 0; i < 30; ++i)
        pixel(img, 32 + (i * 9) % 32, (i * 13) % 32, dirtDark);

    // tile 2: stone
    fillRect(img, 64, 0, 32, 32, stone);
    outlineRect(img, 64, 0, 16, 16, stoneDark);
    outlineRect(img, 80, 16, 16, 16, stoneDark);
    outlineRect(img, 64, 16, 16, 16, stoneDark);
    outlineRect(img, 80, 0, 16, 16, stoneDark);

    // tile 3: metal platform
    fillRect(img, 96, 0, 32, 32, metal);
    fillRect(img, 96, 0, 32, 4, metalLight);
    fillRect(img, 96, 28, 32, 4, sf::Color(40, 48, 72));
    for (unsigned int x = 4; x < 32; x += 8)
    {
        pixel(img, 96 + x, 6, metalLight);
        pixel(img, 96 + x, 7, metalLight);
    }
    return img;
}

// ---------------------------------------------------------------- 32x32 player
sf::Image buildPlayer()
{
    sf::Image img = makeImage(32, 32);
    const sf::Color body(80, 190, 230), bodyDark(46, 120, 168);
    const sf::Color visor(240, 250, 255), visorShade(120, 200, 240);
    const sf::Color accent(250, 200, 80);

    // body
    fillRect(img, 8, 10, 16, 16, body);
    outlineRect(img, 8, 10, 16, 16, bodyDark);
    // head
    fillRect(img, 10, 2, 12, 10, body);
    outlineRect(img, 10, 2, 12, 10, bodyDark);
    // visor
    fillRect(img, 12, 5, 8, 4, visor);
    fillRect(img, 12, 5, 8, 1, visorShade);
    // feet
    fillRect(img, 8, 26, 6, 5, bodyDark);
    fillRect(img, 18, 26, 6, 5, bodyDark);
    // chest light
    fillRect(img, 14, 14, 4, 4, accent);
    // arms
    fillRect(img, 5, 12, 3, 10, bodyDark);
    fillRect(img, 24, 12, 3, 10, bodyDark);
    return img;
}

// ---------------------------------------------------------------- 32x32 enemy
sf::Image buildEnemy()
{
    sf::Image img = makeImage(32, 32);
    const sf::Color shell(220, 90, 90), shellDark(150, 50, 60);
    const sf::Color eye(255, 240, 160), spike(255, 160, 120);

    fillRect(img, 4, 12, 24, 16, shell);
    outlineRect(img, 4, 12, 24, 16, shellDark);
    // spikes
    for (unsigned int x = 6; x < 26; x += 6)
        fillRect(img, x, 8, 4, 4, spike);
    // eyes
    fillRect(img, 9, 17, 5, 5, eye);
    fillRect(img, 18, 17, 5, 5, eye);
    fillRect(img, 11, 19, 2, 2, shellDark);
    fillRect(img, 20, 19, 2, 2, shellDark);
    // feet
    fillRect(img, 6, 28, 7, 3, shellDark);
    fillRect(img, 19, 28, 7, 3, shellDark);
    return img;
}

// ---------------------------------------------------------------- 24x24 coin
sf::Image buildCoin()
{
    sf::Image img = makeImage(24, 24);
    const sf::Color gold(255, 200, 70), goldDark(210, 150, 40), shine(255, 245, 190);

    // filled circle
    for (unsigned int y = 0; y < 24; ++y)
        for (unsigned int x = 0; x < 24; ++x)
        {
            const float dx = static_cast<float>(x) - 11.5f;
            const float dy = static_cast<float>(y) - 11.5f;
            const float d = std::sqrt(dx * dx + dy * dy);
            if (d <= 11.f) img.setPixel(x, y, d > 9.f ? goldDark : gold);
        }
    fillRect(img, 9, 7, 6, 2, shine);
    fillRect(img, 7, 9, 2, 4, shine);
    return img;
}

// ---------------------------------------------------------------- 48x48 portal
sf::Image buildPortal()
{
    sf::Image img = makeImage(48, 48);
    const sf::Color ring(150, 90, 255), core(220, 190, 255), glow(110, 60, 200);

    for (unsigned int y = 0; y < 48; ++y)
        for (unsigned int x = 0; x < 48; ++x)
        {
            const float dx = static_cast<float>(x) - 23.5f;
            const float dy = static_cast<float>(y) - 23.5f;
            const float d = std::sqrt(dx * dx + dy * dy);
            if (d <= 22.f && d >= 17.f) img.setPixel(x, y, ring);
            else if (d < 17.f) img.setPixel(x, y, d < 10.f ? core : glow);
        }
    return img;
}

// ---------------------------------------------------------------- 16x16 glow
sf::Image buildParticle()
{
    sf::Image img = makeImage(16, 16);
    for (unsigned int y = 0; y < 16; ++y)
        for (unsigned int x = 0; x < 16; ++x)
        {
            const float dx = static_cast<float>(x) - 7.5f;
            const float dy = static_cast<float>(y) - 7.5f;
            const float d = std::sqrt(dx * dx + dy * dy) / 7.5f;
            if (d <= 1.f)
            {
                const auto a = static_cast<sf::Uint8>(255.f * (1.f - d) * (1.f - d));
                img.setPixel(x, y, sf::Color(255, 255, 255, a));
            }
        }
    return img;
}

} // namespace

void buildPlaceholderArt(boil2d::Resources& resources)
{
    resources.embedTexture("art/tiles", buildTiles(), false);
    resources.embedTexture("art/player", buildPlayer(), false);
    resources.embedTexture("art/enemy", buildEnemy(), false);
    resources.embedTexture("art/coin", buildCoin(), true);
    resources.embedTexture("art/portal", buildPortal(), true);
    resources.embedTexture("art/particle", buildParticle(), true);
}

// ================================================================== audio
namespace
{

constexpr int SAMPLE_RATE = 44100;

using Samples = std::vector<sf::Int16>;

Samples tone(float freqStart, float freqEnd, float seconds, float amplitude = 0.5f,
             bool square = false)
{
    const int count = static_cast<int>(seconds * SAMPLE_RATE);
    Samples out(static_cast<std::size_t>(count));
    float phase = 0.f;
    for (int i = 0; i < count; ++i)
    {
        const float t = static_cast<float>(i) / count;
        const float freq = freqStart + (freqEnd - freqStart) * t;
        phase += 2.f * 3.14159265f * freq / SAMPLE_RATE;

        float s = square ? (std::sin(phase) > 0.f ? 1.f : -1.f) : std::sin(phase);
        const float envelope = (1.f - t) * (1.f - t); // fast decay
        out[static_cast<std::size_t>(i)] =
            static_cast<sf::Int16>(s * envelope * amplitude * 32000.f);
    }
    return out;
}

Samples noise(float seconds, float amplitude = 0.4f, float decay = 3.f)
{
    const int count = static_cast<int>(seconds * SAMPLE_RATE);
    Samples out(static_cast<std::size_t>(count));
    unsigned int seed = 12345u;
    for (int i = 0; i < count; ++i)
    {
        seed = seed * 1664525u + 1013904223u;
        const float white = (static_cast<float>(seed >> 16 & 0x7FFF) / 16384.f) - 1.f;
        const float t = static_cast<float>(i) / count;
        out[static_cast<std::size_t>(i)] =
            static_cast<sf::Int16>(white * std::pow(1.f - t, decay) * amplitude * 32000.f);
    }
    return out;
}

void append(Samples& dst, const Samples& src)
{
    dst.insert(dst.end(), src.begin(), src.end());
}

void embed(boil2d::Resources& resources, const std::string& key, const Samples& samples)
{
    sf::SoundBuffer buffer;
    if (buffer.loadFromSamples(samples.data(), samples.size(), 1, SAMPLE_RATE))
        resources.embedSoundBuffer(key, buffer);
}

} // namespace

void buildPlaceholderAudio(boil2d::Resources& resources)
{
    embed(resources, "sfx/jump", tone(240.f, 560.f, 0.16f, 0.5f));
    embed(resources, "sfx/land", tone(120.f, 60.f, 0.12f, 0.55f));

    Samples coin;
    append(coin, tone(988.f, 988.f, 0.06f, 0.4f, true));
    append(coin, tone(1319.f, 1319.f, 0.10f, 0.4f, true));
    embed(resources, "sfx/coin", coin);

    Samples hit;
    append(hit, tone(320.f, 70.f, 0.16f, 0.5f, true));
    append(hit, noise(0.12f, 0.35f));
    embed(resources, "sfx/hit", hit);

    Samples enemy;
    append(enemy, tone(520.f, 110.f, 0.14f, 0.45f, true));
    append(enemy, noise(0.10f, 0.30f));
    embed(resources, "sfx/enemy", enemy);

    Samples win;
    append(win, tone(523.f, 523.f, 0.09f, 0.42f, true));
    append(win, tone(659.f, 659.f, 0.09f, 0.42f, true));
    append(win, tone(784.f, 784.f, 0.09f, 0.42f, true));
    append(win, tone(1046.f, 1046.f, 0.22f, 0.42f, true));
    embed(resources, "sfx/win", win);
}

} // namespace game
