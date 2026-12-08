////////////////////////////////////////////////////////////
// boil2d — Time
// Timer / stopwatch utilities on top of sf::Clock.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_CORE_TIME_HPP
#define BOIL2D_CORE_TIME_HPP

#include <SFML/System/Clock.hpp>

namespace boil2d
{

/// Counts down from a duration. Useful for cooldowns and spawn timers.
class Timer
{
public:
    Timer() = default;
    explicit Timer(float seconds, bool repeat = false) { start(seconds, repeat); }

    void start(float seconds, bool repeat = false)
    {
        m_duration = seconds;
        m_repeat = repeat;
        m_remaining = seconds;
        m_running = true;
    }

    void stop() { m_running = false; m_remaining = 0.f; }
    void pause() { m_running = false; }
    void resume() { if (m_remaining > 0.f) m_running = true; }

    /// Advance the timer; returns true exactly when it expires.
    bool update(float dt)
    {
        if (!m_running) return false;
        m_remaining -= dt;
        if (m_remaining > 1e-4f) return false;

        if (m_repeat)
            m_remaining += m_duration;
        else
            m_running = false;
        return true;
    }

    bool running() const { return m_running; }
    float remaining() const { return m_remaining > 0.f ? m_remaining : 0.f; }
    float duration() const { return m_duration; }
    /// 0 at start → 1 when expired.
    float progress() const
    {
        if (m_duration <= 0.f) return 1.f;
        return 1.f - (m_remaining / m_duration);
    }

private:
    float m_duration = 0.f;
    float m_remaining = 0.f;
    bool m_repeat = false;
    bool m_running = false;
};

/// Measures elapsed real time (resumable).
class Stopwatch
{
public:
    void start() { m_clock.restart(); m_running = true; m_accumulated = 0.f; }
    void reset() { m_clock.restart(); m_accumulated = 0.f; }

    void pause()
    {
        if (!m_running) return;
        m_accumulated += m_clock.getElapsedTime().asSeconds();
        m_running = false;
    }

    void resume()
    {
        if (m_running) return;
        m_clock.restart();
        m_running = true;
    }

    float elapsed() const
    {
        return m_accumulated + (m_running ? m_clock.getElapsedTime().asSeconds() : 0.f);
    }

private:
    sf::Clock m_clock;
    float m_accumulated = 0.f;
    bool m_running = false;
};

/// One-shot real-time clock used by the engine's fixed-timestep loop.
class FrameClock
{
public:
    float restart() { return m_clock.restart().asSeconds(); }

private:
    sf::Clock m_clock;
};

} // namespace boil2d

#endif // BOIL2D_CORE_TIME_HPP
