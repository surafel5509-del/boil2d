#include <boil2d/graphics/Animation.hpp>

#include <algorithm>
#include <cmath>

namespace boil2d
{

// ------------------------------------------------------------------ SpriteSheet
SpriteSheet::SpriteSheet(sf::Texture& texture, unsigned int frameWidth, unsigned int frameHeight)
: m_texture(&texture)
{
    const sf::Vector2u size = texture.getSize();
    const unsigned int columns = frameWidth > 0 ? size.x / frameWidth : 0;
    const unsigned int rows = frameHeight > 0 ? size.y / frameHeight : 0;
    setGrid(frameWidth, frameHeight, columns, columns * rows);
}

void SpriteSheet::setGrid(unsigned int frameWidth, unsigned int frameHeight,
                          unsigned int columns, unsigned int count)
{
    m_frameWidth = frameWidth;
    m_frameHeight = frameHeight;
    m_columns = columns;
    m_count = count;
}

Recti SpriteSheet::frameRect(unsigned int index) const
{
    if (m_columns == 0 || index >= m_count) return Recti();
    const unsigned int col = index % m_columns;
    const unsigned int row = index / m_columns;
    return Recti(static_cast<int>(col * m_frameWidth), static_cast<int>(row * m_frameHeight),
                 static_cast<int>(m_frameWidth), static_cast<int>(m_frameHeight));
}

void SpriteSheet::addRegion(const std::string& name, const Recti& rect)
{
    m_regions[name] = rect;
}

const Recti* SpriteSheet::region(const std::string& name) const
{
    auto it = m_regions.find(name);
    return it == m_regions.end() ? nullptr : &it->second;
}

// ------------------------------------------------------------------ Animation
void Animation::addFrames(const std::vector<Recti>& rects, float durationEach)
{
    for (const Recti& r : rects) addFrame(r, durationEach);
}

float Animation::duration() const
{
    float total = 0.f;
    for (const AnimFrame& f : m_frames) total += f.duration;
    return total;
}

Recti Animation::frameAt(float t) const
{
    if (m_frames.empty()) return Recti();

    const float total = duration();
    if (total <= 0.f) return m_frames.front().rect;

    if (m_loop)
    {
        if (m_pingPong && m_frames.size() > 1)
        {
            const float cycle = total * 2.f;
            t = std::fmod(t, cycle);
            if (t > total) t = cycle - t; // walk backwards
        }
        else
        {
            t = std::fmod(t, total);
        }
    }
    else
    {
        t = clamp(t, 0.f, total - 1e-5f);
    }

    float acc = 0.f;
    for (const AnimFrame& f : m_frames)
    {
        acc += f.duration;
        if (t < acc) return f.rect;
    }
    return m_frames.back().rect;
}

// ------------------------------------------------------------------ Animator
bool Animator::play(const std::string& name, bool restart)
{
    if (!restart && m_current == name) return false;
    if (m_animations.find(name) == m_animations.end()) return false;

    m_current = name;
    m_time = 0.f;
    m_finished = false;
    return true;
}

void Animator::update(float dt)
{
    if (m_current.empty()) return;
    const Animation& anim = m_animations[m_current];

    m_time += dt * m_speed;

    if (!anim.looping() && m_time >= anim.duration())
    {
        if (!m_finished)
        {
            m_finished = true;
            if (m_onFinish) m_onFinish();
        }
    }
}

void Animator::applyTo(sf::Sprite& sprite) const
{
    if (m_current.empty()) return;
    auto it = m_animations.find(m_current);
    if (it == m_animations.end()) return;

    sprite.setTextureRect(it->second.frameAt(m_time));
}

} // namespace boil2d
