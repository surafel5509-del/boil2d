#include <boil2d/graphics/Transition.hpp>

#include <SFML/Graphics/RenderTarget.hpp>

namespace boil2d
{

void Transition::start(TransitionType type, float halfDuration, std::function<void()> midpoint)
{
    m_type = type;
    m_halfDuration = std::max(0.05f, halfDuration);
    m_phase = Phase::Out;
    m_timer = 0.f;
    m_cover = 0.f;
    m_active = true;
    m_midpointFired = false;
    m_midpoint = std::move(midpoint);
}

void Transition::fadeIn(float duration)
{
    m_type = TransitionType::Fade;
    m_halfDuration = std::max(0.05f, duration);
    m_phase = Phase::In;
    m_timer = 0.f;
    m_cover = 1.f;
    m_active = true;
    m_midpointFired = true;
    m_midpoint = nullptr;
}

void Transition::fadeOut(float duration)
{
    m_type = TransitionType::Fade;
    m_halfDuration = std::max(0.05f, duration);
    m_phase = Phase::Out;
    m_timer = 0.f;
    m_cover = 0.f;
    m_active = true;
    m_midpointFired = true;
    m_midpoint = nullptr;
}

void Transition::update(float dt)
{
    if (m_flashDuration > 0.f)
    {
        m_flashTimer += dt;
        const float t = clamp(m_flashTimer / m_flashDuration, 0.f, 1.f);
        m_flashColor.a = static_cast<sf::Uint8>((1.f - t) * 255.f);
        if (t >= 1.f) m_flashDuration = 0.f;
    }

    if (!m_active) return;

    m_timer += dt;
    const float t = clamp(m_timer / m_halfDuration, 0.f, 1.f);

    switch (m_phase)
    {
        case Phase::Out:
            m_cover = ease::inOutCubic(t);
            if (t >= 1.f)
            {
                m_cover = 1.f;
                m_phase = Phase::Mid;
                m_timer = 0.f;
            }
            break;

        case Phase::Mid:
            if (!m_midpointFired)
            {
                m_midpointFired = true;
                if (m_midpoint) m_midpoint();
            }
            m_phase = Phase::In;
            m_timer = 0.f;
            break;

        case Phase::In:
            m_cover = 1.f - ease::inOutCubic(t);
            if (t >= 1.f)
            {
                m_cover = 0.f;
                m_active = false;
            }
            break;
    }
}

void Transition::draw(sf::RenderTarget& target) const
{
    const sf::Vector2f size(target.getView().getSize());
    const sf::Vector2f center(target.getView().getCenter());

    if (m_active && m_cover > 0.001f)
    {
        sf::RectangleShape cover(size * 2.f);
        cover.setFillColor(sf::Color(0, 0, 0, static_cast<sf::Uint8>(m_cover * 255.f)));

        switch (m_type)
        {
            case TransitionType::SlideLeft:
                cover.setPosition(center.x - size.x * 2.f * (1.f - m_cover), center.y - size.y);
                break;
            case TransitionType::SlideRight:
                cover.setPosition(center.x + size.x * 2.f * (1.f - m_cover) - size.x * 2.f, center.y - size.y);
                break;
            case TransitionType::SlideUp:
                cover.setPosition(center.x - size.x, center.y - size.y * 2.f * (1.f - m_cover) - size.y);
                break;
            case TransitionType::SlideDown:
                cover.setPosition(center.x - size.x, center.y + size.y * 2.f * (1.f - m_cover) - size.y * 2.f);
                break;
            case TransitionType::Fade:
            default:
                cover.setPosition(center.x - size.x, center.y - size.y);
                break;
        }
        target.draw(cover);
    }

    if (m_flashDuration > 0.f && m_flashColor.a > 0)
    {
        sf::RectangleShape flash(size * 2.f);
        flash.setPosition(center.x - size.x, center.y - size.y);
        flash.setFillColor(m_flashColor);
        target.draw(flash);
    }
}

void Transition::flash(const sf::Color& color, float duration)
{
    m_flashColor = color;
    m_flashDuration = std::max(0.01f, duration);
    m_flashTimer = 0.f;
}

} // namespace boil2d
