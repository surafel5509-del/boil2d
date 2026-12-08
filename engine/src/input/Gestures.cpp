#include <boil2d/input/Gestures.hpp>

#include <cmath>

namespace boil2d
{

namespace
{
constexpr unsigned int MOUSE_FINGER = 9999u;
} // namespace

void GestureDetector::beginFinger(unsigned int id, Vec2 pos, bool fromMouse)
{
    if (m_fingers.size() >= 5) return;

    Finger f;
    f.id = id;
    f.fromMouse = fromMouse;
    f.start = pos;
    f.current = pos;
    m_fingers.push_back(f);

    if (m_fingers.size() == 2)
    {
        m_lastPinchDistance = length(m_fingers[0].current - m_fingers[1].current);
    }
}

void GestureDetector::moveFinger(unsigned int id, Vec2 pos)
{
    for (Finger& f : m_fingers)
    {
        if (f.id != id) continue;
        if (length(pos - f.start) > m_settings.tapMaxDistance)
            f.moved = true;
        f.current = pos;
        break;
    }

    // pinch
    if (m_fingers.size() == 2)
    {
        const float dist = length(m_fingers[0].current - m_fingers[1].current);
        if (m_lastPinchDistance >= 0.f)
            m_pinchDelta += dist - m_lastPinchDistance;
        m_lastPinchDistance = dist;
    }
}

void GestureDetector::endFinger(unsigned int id)
{
    for (std::size_t i = 0; i < m_fingers.size(); ++i)
    {
        Finger& f = m_fingers[i];
        if (f.id != id) continue;

        const Vec2 delta = f.current - f.start;
        const float dist = length(delta);
        const float speed = f.elapsed > 1e-4f ? dist / f.elapsed : 0.f;

        if (!f.moved && f.elapsed <= m_settings.tapMaxTime && !f.longPressFired)
        {
            if (m_timeSinceLastTap <= m_settings.doubleTapWindow &&
                length(f.start - m_lastTapPos) < m_settings.tapMaxDistance * 2.f)
            {
                m_doubleTap = true;
                m_timeSinceLastTap = 1e9f;
            }
            else
            {
                m_tap = true;
                m_tapPos = f.start;
                m_timeSinceLastTap = 0.f;
                m_lastTapPos = f.start;
            }
        }
        else if (dist >= m_settings.swipeMinDistance && f.elapsed <= 0.6f && !f.longPressFired)
        {
            m_swipe = true;
            m_swipeData.start = f.start;
            m_swipeData.end = f.current;
            m_swipeData.direction = normalized(delta);
            m_swipeData.distance = dist;
            m_swipeData.speed = speed;
        }

        m_fingers.erase(m_fingers.begin() + static_cast<long>(i));
        if (m_fingers.size() < 2) m_lastPinchDistance = -1.f;
        break;
    }
}

void GestureDetector::handleEvent(const sf::Event& event)
{
    switch (event.type)
    {
        case sf::Event::TouchBegan:
            beginFinger(event.touch.finger,
                        Vec2(static_cast<float>(event.touch.x), static_cast<float>(event.touch.y)),
                        false);
            break;
        case sf::Event::TouchMoved:
            moveFinger(event.touch.finger,
                       Vec2(static_cast<float>(event.touch.x), static_cast<float>(event.touch.y)));
            break;
        case sf::Event::TouchEnded:
            endFinger(event.touch.finger);
            break;

        case sf::Event::MouseButtonPressed:
            if (m_settings.enableMouse)
                beginFinger(MOUSE_FINGER,
                            Vec2(static_cast<float>(event.mouseButton.x),
                                 static_cast<float>(event.mouseButton.y)),
                            true);
            break;
        case sf::Event::MouseMoved:
            if (m_settings.enableMouse)
                moveFinger(MOUSE_FINGER,
                           Vec2(static_cast<float>(event.mouseMove.x),
                                static_cast<float>(event.mouseMove.y)));
            break;
        case sf::Event::MouseButtonReleased:
            if (m_settings.enableMouse) endFinger(MOUSE_FINGER);
            break;

        default:
            break;
    }
}

void GestureDetector::update(float dt)
{
    m_timeSinceLastTap += dt;

    for (Finger& f : m_fingers)
    {
        f.elapsed += dt;
        if (!f.moved && !f.longPressFired && f.elapsed >= m_settings.longPressTime)
        {
            f.longPressFired = true;
            m_longPress = true;
            m_longPressPos = f.start;
        }
    }
}

void GestureDetector::endFrame()
{
    m_tap = m_doubleTap = m_longPress = m_swipe = false;
    m_swipeData = Swipe();
    m_pinchDelta = 0.f;
}

} // namespace boil2d
