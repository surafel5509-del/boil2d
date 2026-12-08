////////////////////////////////////////////////////////////
// boil2d — Animation
// Sprite sheets, frame animations and an animator that plays
// them onto an sf::Sprite (loop, ping-pong, speed, events).
////////////////////////////////////////////////////////////
#ifndef BOIL2D_GRAPHICS_ANIMATION_HPP
#define BOIL2D_GRAPHICS_ANIMATION_HPP

#include <boil2d/core/Math.hpp>

#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

#include <functional>
#include <map>
#include <string>
#include <vector>

namespace boil2d
{

/// Grid-based sprite sheet with named regions/animations.
class SpriteSheet
{
public:
    SpriteSheet() = default;
    SpriteSheet(sf::Texture& texture, unsigned int frameWidth, unsigned int frameHeight);

    void setTexture(sf::Texture& texture) { m_texture = &texture; }
    void setGrid(unsigned int frameWidth, unsigned int frameHeight,
                 unsigned int columns, unsigned int count);

    /// Rect for a frame index (row-major).
    Recti frameRect(unsigned int index) const;

    /// Rect by pixel region name (set via addRegion).
    void addRegion(const std::string& name, const Recti& rect);
    const Recti* region(const std::string& name) const;

    sf::Texture* texture() const { return m_texture; }

private:
    sf::Texture* m_texture = nullptr;
    unsigned int m_frameWidth = 0, m_frameHeight = 0;
    unsigned int m_columns = 0, m_count = 0;
    std::map<std::string, Recti> m_regions;
};

/// One named animation: a sequence of texture rects with durations.
struct AnimFrame
{
    Recti rect;
    float duration = 0.1f; // seconds
};

class Animation
{
public:
    Animation() = default;
    explicit Animation(const std::string& name) : m_name(name) {}

    void addFrame(const Recti& rect, float duration) { m_frames.push_back({rect, duration}); }
    void addFrames(const std::vector<Recti>& rects, float durationEach);

    const std::string& name() const { return m_name; }
    bool empty() const { return m_frames.empty(); }
    std::size_t frameCount() const { return m_frames.size(); }
    float duration() const;

    /// Current frame rect at time `t` (seconds since animation start).
    Recti frameAt(float t) const;

    void setLooping(bool loop) { m_loop = loop; }
    void setPingPong(bool pingPong) { m_pingPong = pingPong; }
    bool looping() const { return m_loop; }

private:
    std::string m_name;
    std::vector<AnimFrame> m_frames;
    bool m_loop = true;
    bool m_pingPong = false;
};

/// Plays animations and writes the result to an sf::Sprite.
class Animator
{
public:
    Animator() = default;

    void add(const Animation& anim) { m_animations[anim.name()] = anim; }
    bool has(const std::string& name) const { return m_animations.count(name) > 0; }

    /// Start (or continue) playing. Returns true if the animation changed.
    bool play(const std::string& name, bool restart = false);

    void update(float dt);
    void applyTo(sf::Sprite& sprite) const;

    void setSpeed(float speed) { m_speed = speed; }
    float speed() const { return m_speed; }

    const std::string& current() const { return m_current; }
    bool finished() const { return m_finished; }
    /// Fires each time a non-looping animation completes.
    void setOnFinish(std::function<void()> callback) { m_onFinish = std::move(callback); }

private:
    std::map<std::string, Animation> m_animations;
    std::string m_current;
    float m_time = 0.f;
    float m_speed = 1.f;
    bool m_finished = false;
    std::function<void()> m_onFinish;
};

} // namespace boil2d

#endif // BOIL2D_GRAPHICS_ANIMATION_HPP
