////////////////////////////////////////////////////////////
// boil2d — Gestures
// Touch gesture recognition: tap, double tap, long press,
// swipe and pinch. Mouse input emulates one finger on desktop.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_INPUT_GESTURES_HPP
#define BOIL2D_INPUT_GESTURES_HPP

#include <boil2d/core/Math.hpp>

#include <SFML/Window/Event.hpp>

#include <vector>

namespace boil2d
{

struct Swipe
{
    Vec2 start;
    Vec2 end;
    Vec2 direction;   // normalized
    float distance = 0.f;
    float speed = 0.f; // px/s
};

class GestureDetector
{
public:
    struct Settings
    {
        float tapMaxTime = 0.25f;        // s
        float tapMaxDistance = 24.f;     // px
        float doubleTapWindow = 0.35f;   // s
        float longPressTime = 0.55f;     // s
        float swipeMinDistance = 48.f;   // px
        bool enableMouse = true;
    };

    GestureDetector() = default;
    explicit GestureDetector(const Settings& settings) : m_settings(settings) {}

    void handleEvent(const sf::Event& event);
    /// Advance timers (long press, double-tap window). Call once per frame.
    void update(float dt);
    /// Clear per-frame results. Call after consuming them.
    void endFrame();

    // -------------------------------------------------- results (valid until endFrame)
    bool tapped() const { return m_tap; }
    Vec2 tapPosition() const { return m_tapPos; }
    bool doubleTapped() const { return m_doubleTap; }
    bool longPressed() const { return m_longPress; }
    Vec2 longPressPosition() const { return m_longPressPos; }
    bool swiped() const { return m_swipe; }
    const Swipe& swipe() const { return m_swipeData; }
    /// Pinch scale delta this frame (positive = spread). 0 when no pinch.
    float pinchDelta() const { return m_pinchDelta; }

private:
    struct Finger
    {
        unsigned int id = 0;
        bool fromMouse = false;
        Vec2 start;
        Vec2 current;
        float elapsed = 0.f;
        bool moved = false;
        bool longPressFired = false;
        bool active = true;
    };

    void beginFinger(unsigned int id, Vec2 pos, bool fromMouse);
    void moveFinger(unsigned int id, Vec2 pos);
    void endFinger(unsigned int id);

    Settings m_settings;
    std::vector<Finger> m_fingers;

    // pinch bookkeeping
    float m_lastPinchDistance = -1.f;

    // per-frame results
    bool m_tap = false, m_doubleTap = false, m_longPress = false, m_swipe = false;
    Vec2 m_tapPos, m_longPressPos;
    Swipe m_swipeData;
    float m_pinchDelta = 0.f;

    float m_timeSinceLastTap = 1e9f;
    Vec2 m_lastTapPos;
};

} // namespace boil2d

#endif // BOIL2D_INPUT_GESTURES_HPP
