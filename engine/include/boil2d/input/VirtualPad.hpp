////////////////////////////////////////////////////////////
// boil2d — Virtual gamepad
// On-screen floating stick + action buttons for touch devices.
// Also usable with the mouse on desktop for testing.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_INPUT_VIRTUALPAD_HPP
#define BOIL2D_INPUT_VIRTUALPAD_HPP

#include <boil2d/core/Math.hpp>
#include <boil2d/input/Input.hpp>

#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/Window/Event.hpp>

#include <string>
#include <vector>

namespace boil2d
{

class Config;
class Resources;

class VirtualPad
{
public:
    struct Button
    {
        std::string action;      // input action to drive
        std::string label;       // short glyph ("A", "JUMP"...)
        VirtualButton id = VirtualButton::A;
        Vec2 anchor;             // position in 0..1 screen fractions
        float radius = 42.f;
        bool down = false;
    };

    VirtualPad() = default;

    /// Configure from "input/virtual_pad" config section, or use defaults.
    void configure(const Config& config, Resources& resources);
    void setFont(const sf::Font& font) { m_text.setFont(font); }

    void setEnabled(bool enabled) { m_enabled = enabled; }
    bool enabled() const { return m_enabled; }

    void addButton(const std::string& action, const std::string& label,
                   VirtualButton id, Vec2 anchor, float radius = 42.f);
    void clearButtons() { m_buttons.clear(); }

    /// Feed window events (touch + optional mouse emulation).
    void handleEvent(const sf::Event& event, const sf::RenderWindow& window);

    // -------------------------------------------------- queries
    Vec2 stick() const;                    // -1..1, dead-zone applied
    bool buttonDown(VirtualButton id) const;
    bool actionDown(const std::string& action) const;

    // -------------------------------------------------- rendering (screen space)
    void update();
    void draw(sf::RenderTarget& target, sf::RenderStates states = sf::RenderStates::Default) const;

private:
    struct TouchPoint
    {
        unsigned int finger = 0;
        Vec2 position;
        Vec2 origin;
        bool onStick = false;
        int buttonIndex = -1;
        bool fromMouse = false;
    };

    Vec2 toPixels(const Vec2& anchor, const sf::RenderTarget& target) const;

    std::vector<Button> m_buttons;
    std::vector<TouchPoint> m_touches;

    bool m_enabled = false;
    bool m_mouseEmulation = true;
    bool m_stickActive = false;
    Vec2 m_stickOrigin;
    Vec2 m_stickPosition;

    float m_stickRadius = 88.f;
    float m_deadZone = 0.18f;

    sf::Text m_text;
    Vec2 m_windowSize{960.f, 540.f};
};

} // namespace boil2d

#endif // BOIL2D_INPUT_VIRTUALPAD_HPP
