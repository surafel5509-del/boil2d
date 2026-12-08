////////////////////////////////////////////////////////////
// boil2d — Input
// Action-based input mapping over keyboard, mouse, gamepad
// and the on-screen virtual pad. Actions are named strings
// ("jump", "fire") so games bind devices without touching code.
//
// Edge semantics: pressed()/released() are per rendered frame,
// safe against multiple fixed updates consuming one tap.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_INPUT_INPUT_HPP
#define BOIL2D_INPUT_INPUT_HPP

#include <boil2d/core/Math.hpp>

#include <SFML/Window/Event.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

#include <map>
#include <set>
#include <string>
#include <vector>

namespace boil2d
{

class Config;
class VirtualPad;

/// Buttons on the virtual (on-screen) gamepad.
enum class VirtualButton
{
    None = 0,
    A, B, X, Y,
    StickUp, StickDown, StickLeft, StickRight
};

namespace input_keys
{
/// Parse a key name ("Space", "A", "Left", "LShift" ...). Unknown → sf::Keyboard::KeyCount.
sf::Keyboard::Key keyFromName(const std::string& name);
std::string keyName(sf::Keyboard::Key key);
} // namespace input_keys

class InputManager
{
public:
    InputManager() = default;

    // -------------------------------------------------- bindings
    void bindKey(const std::string& action, sf::Keyboard::Key key);
    void bindMouseButton(const std::string& action, sf::Mouse::Button button);
    void bindGamepadButton(const std::string& action, unsigned int button);
    void bindVirtual(const std::string& action, VirtualButton button);
    void clearBindings(const std::string& action);

    /// Load bindings from config section "input/actions":
    ///   "jump": { "keys": ["Space","W"], "gamepad": [0], "virtual": "A" }
    void bindFromConfig(const Config& config);

    // -------------------------------------------------- per-frame state
    void handleEvent(const sf::Event& event);
    /// Commit frame edges. Call once at the end of each rendered frame.
    void endFrame();

    bool isDown(const std::string& action) const;
    bool pressed(const std::string& action) const;
    bool released(const std::string& action) const;

    /// Analog axis from two actions: -1 .. +1.
    float axis(const std::string& negative, const std::string& positive) const;

    /// Virtual pad stick, -1..1 per axis (falls back to gamepad left stick).
    Vec2 stick() const;

    // -------------------------------------------------- raw access
    bool keyDown(sf::Keyboard::Key key) const { return m_keys[static_cast<int>(key)]; }
    bool mouseDown(sf::Mouse::Button b) const { return m_mouse[static_cast<int>(b)]; }
    Vec2 mousePosition() const { return m_mousePosition; }
    float wheelDelta() const { return m_wheelDelta; }
    const std::string& textInput() const { return m_textInput; }

    void setVirtualPad(VirtualPad* pad) { m_virtualPad = pad; }
    VirtualPad* virtualPad() const { return m_virtualPad; }

    /// "Any input happened this frame" — for skipping cutscenes etc.
    bool anyActivity() const;

private:
    struct Binding
    {
        enum class Kind { Key, MouseButton, GamepadButton, Virtual } kind;
        int code = 0; // key / button / VirtualButton value
    };

    bool bindingDown(const Binding& b) const;

    std::map<std::string, std::vector<Binding>> m_bindings;
    std::map<std::string, bool> m_cur;
    std::map<std::string, bool> m_prev;

    bool m_keys[static_cast<int>(sf::Keyboard::KeyCount)]{};
    bool m_mouse[static_cast<int>(sf::Mouse::ButtonCount)]{};
    bool m_gamepad[32]{};
    Vec2 m_mousePosition;
    float m_wheelDelta = 0.f;
    std::string m_textInput;
    bool m_activity = false;

    VirtualPad* m_virtualPad = nullptr;
};

} // namespace boil2d

#endif // BOIL2D_INPUT_INPUT_HPP
