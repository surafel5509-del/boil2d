////////////////////////////////////////////////////////////
// boil2d — Transitions
// Screen transitions (fade in/out, slide) with easing, plus
// a flash effect for impacts. Driven per-frame; states can
// chain scene switches on the `midpoint` callback.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_GRAPHICS_TRANSITION_HPP
#define BOIL2D_GRAPHICS_TRANSITION_HPP

#include <boil2d/core/Math.hpp>

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderWindow.hpp>

#include <functional>

namespace boil2d
{

enum class TransitionType
{
    Fade,
    SlideLeft,
    SlideRight,
    SlideUp,
    SlideDown
};

class Transition
{
public:
    /// Start a full transition: fade/slide out → midpoint() → back in.
    void start(TransitionType type, float halfDuration,
               std::function<void()> midpoint = nullptr);

    /// Single-direction fade to opaque (used for scene shutdown).
    void fadeIn(float duration);
    void fadeOut(float duration);

    void update(float dt);
    void draw(sf::RenderTarget& target) const;

    bool active() const { return m_active; }
    /// True while the screen is fully covered (safe moment to swap scenes).
    bool covered() const { return m_active && m_phase == Phase::Mid && m_cover >= 1.f; }

    /// Full-screen impact flash (trauma-style). Independent of transitions.
    void flash(const sf::Color& color, float duration);

private:
    enum class Phase { Out, Mid, In };

    TransitionType m_type = TransitionType::Fade;
    Phase m_phase = Phase::In;
    float m_halfDuration = 0.4f;
    float m_timer = 0.f;
    float m_cover = 0.f;    // 0 = clear, 1 = fully covered
    bool m_active = false;
    bool m_midpointFired = false;
    std::function<void()> m_midpoint;

    // flash
    sf::Color m_flashColor{255, 255, 255, 0};
    float m_flashTimer = 0.f;
    float m_flashDuration = 0.f;
};

} // namespace boil2d

#endif // BOIL2D_GRAPHICS_TRANSITION_HPP
