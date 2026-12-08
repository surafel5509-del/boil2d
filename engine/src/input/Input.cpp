#include <boil2d/input/Input.hpp>
#include <boil2d/input/VirtualPad.hpp>
#include <boil2d/core/Config.hpp>
#include <boil2d/core/Logger.hpp>

#include <SFML/Window/Joystick.hpp>

#include <algorithm>

namespace boil2d
{

// ------------------------------------------------------------------ key names
namespace input_keys
{

struct KeyName { const char* name; sf::Keyboard::Key key; };

static const KeyName g_keyNames[] = {
    {"A", sf::Keyboard::A}, {"B", sf::Keyboard::B}, {"C", sf::Keyboard::C},
    {"D", sf::Keyboard::D}, {"E", sf::Keyboard::E}, {"F", sf::Keyboard::F},
    {"G", sf::Keyboard::G}, {"H", sf::Keyboard::H}, {"I", sf::Keyboard::I},
    {"J", sf::Keyboard::J}, {"K", sf::Keyboard::K}, {"L", sf::Keyboard::L},
    {"M", sf::Keyboard::M}, {"N", sf::Keyboard::N}, {"O", sf::Keyboard::O},
    {"P", sf::Keyboard::P}, {"Q", sf::Keyboard::Q}, {"R", sf::Keyboard::R},
    {"S", sf::Keyboard::S}, {"T", sf::Keyboard::T}, {"U", sf::Keyboard::U},
    {"V", sf::Keyboard::V}, {"W", sf::Keyboard::W}, {"X", sf::Keyboard::X},
    {"Y", sf::Keyboard::Y}, {"Z", sf::Keyboard::Z},
    {"Num0", sf::Keyboard::Num0}, {"Num1", sf::Keyboard::Num1}, {"Num2", sf::Keyboard::Num2},
    {"Num3", sf::Keyboard::Num3}, {"Num4", sf::Keyboard::Num4}, {"Num5", sf::Keyboard::Num5},
    {"Num6", sf::Keyboard::Num6}, {"Num7", sf::Keyboard::Num7}, {"Num8", sf::Keyboard::Num8},
    {"Num9", sf::Keyboard::Num9},
    {"Escape", sf::Keyboard::Escape}, {"LControl", sf::Keyboard::LControl},
    {"LShift", sf::Keyboard::LShift}, {"LAlt", sf::Keyboard::LAlt},
    {"RControl", sf::Keyboard::RControl}, {"RShift", sf::Keyboard::RShift},
    {"RAlt", sf::Keyboard::RAlt}, {"Menu", sf::Keyboard::Menu},
    {"LBracket", sf::Keyboard::LBracket}, {"RBracket", sf::Keyboard::RBracket},
    {"SemiColon", sf::Keyboard::SemiColon}, {"Comma", sf::Keyboard::Comma},
    {"Period", sf::Keyboard::Period}, {"Quote", sf::Keyboard::Quote},
    {"Slash", sf::Keyboard::Slash}, {"BackSlash", sf::Keyboard::BackSlash},
    {"Tilde", sf::Keyboard::Tilde}, {"Equal", sf::Keyboard::Equal},
    {"Dash", sf::Keyboard::Dash}, {"Space", sf::Keyboard::Space},
    {"Return", sf::Keyboard::Return}, {"BackSpace", sf::Keyboard::BackSpace},
    {"Tab", sf::Keyboard::Tab}, {"PageUp", sf::Keyboard::PageUp},
    {"PageDown", sf::Keyboard::PageDown}, {"End", sf::Keyboard::End},
    {"Home", sf::Keyboard::Home}, {"Insert", sf::Keyboard::Insert},
    {"Delete", sf::Keyboard::Delete}, {"Add", sf::Keyboard::Add},
    {"Subtract", sf::Keyboard::Subtract}, {"Multiply", sf::Keyboard::Multiply},
    {"Divide", sf::Keyboard::Divide}, {"Left", sf::Keyboard::Left},
    {"Right", sf::Keyboard::Right}, {"Up", sf::Keyboard::Up},
    {"Down", sf::Keyboard::Down},
    {"Numpad0", sf::Keyboard::Numpad0}, {"Numpad1", sf::Keyboard::Numpad1},
    {"Numpad2", sf::Keyboard::Numpad2}, {"Numpad3", sf::Keyboard::Numpad3},
    {"Numpad4", sf::Keyboard::Numpad4}, {"Numpad5", sf::Keyboard::Numpad5},
    {"Numpad6", sf::Keyboard::Numpad6}, {"Numpad7", sf::Keyboard::Numpad7},
    {"Numpad8", sf::Keyboard::Numpad8}, {"Numpad9", sf::Keyboard::Numpad9},
    {"F1", sf::Keyboard::F1}, {"F2", sf::Keyboard::F2}, {"F3", sf::Keyboard::F3},
    {"F4", sf::Keyboard::F4}, {"F5", sf::Keyboard::F5}, {"F6", sf::Keyboard::F6},
    {"F7", sf::Keyboard::F7}, {"F8", sf::Keyboard::F8}, {"F9", sf::Keyboard::F9},
    {"F10", sf::Keyboard::F10}, {"F11", sf::Keyboard::F11}, {"F12", sf::Keyboard::F12},
    {"Pause", sf::Keyboard::Pause},
};

sf::Keyboard::Key keyFromName(const std::string& name)
{
    for (const KeyName& kn : g_keyNames)
        if (name == kn.name) return kn.key;
    Logger::warn("Unknown key name in config: " + name);
    return sf::Keyboard::KeyCount;
}

std::string keyName(sf::Keyboard::Key key)
{
    for (const KeyName& kn : g_keyNames)
        if (kn.key == key) return kn.name;
    return "?";
}

} // namespace input_keys

// ------------------------------------------------------------------ virtual buttons
namespace
{
VirtualButton virtualFromName(const std::string& name)
{
    if (name == "A") return VirtualButton::A;
    if (name == "B") return VirtualButton::B;
    if (name == "X") return VirtualButton::X;
    if (name == "Y") return VirtualButton::Y;
    if (name == "stick_up") return VirtualButton::StickUp;
    if (name == "stick_down") return VirtualButton::StickDown;
    if (name == "stick_left") return VirtualButton::StickLeft;
    if (name == "stick_right") return VirtualButton::StickRight;
    return VirtualButton::None;
}
} // namespace

// ------------------------------------------------------------------ bindings
void InputManager::bindKey(const std::string& action, sf::Keyboard::Key key)
{
    if (key == sf::Keyboard::KeyCount) return;
    m_bindings[action].push_back({Binding::Kind::Key, static_cast<int>(key)});
}

void InputManager::bindMouseButton(const std::string& action, sf::Mouse::Button button)
{
    m_bindings[action].push_back({Binding::Kind::MouseButton, static_cast<int>(button)});
}

void InputManager::bindGamepadButton(const std::string& action, unsigned int button)
{
    m_bindings[action].push_back({Binding::Kind::GamepadButton, static_cast<int>(button)});
}

void InputManager::bindVirtual(const std::string& action, VirtualButton button)
{
    if (button == VirtualButton::None) return;
    m_bindings[action].push_back({Binding::Kind::Virtual, static_cast<int>(button)});
}

void InputManager::clearBindings(const std::string& action)
{
    m_bindings.erase(action);
}

void InputManager::bindFromConfig(const Config& config)
{
    const Json::Value actions = config.section("input/actions");
    if (!actions.isObject()) return;

    for (const std::string& action : actions.getMemberNames())
    {
        const Json::Value& node = actions[action];

        const Json::Value& keys = node["keys"];
        if (keys.isArray())
            for (Json::ArrayIndex i = 0; i < keys.size(); ++i)
                bindKey(action, input_keys::keyFromName(keys[i].asString()));

        const Json::Value& pad = node["gamepad"];
        if (pad.isArray())
            for (Json::ArrayIndex i = 0; i < pad.size(); ++i)
                bindGamepadButton(action, pad[i].asUInt());

        if (node.isMember("virtual"))
            bindVirtual(action, virtualFromName(node["virtual"].asString()));

        if (node.isMember("mouse"))
            bindMouseButton(action, static_cast<sf::Mouse::Button>(node["mouse"].asInt()));
    }
}

// ------------------------------------------------------------------ events
void InputManager::handleEvent(const sf::Event& event)
{
    switch (event.type)
    {
        case sf::Event::KeyPressed:
            if (event.key.code != sf::Keyboard::KeyCount)
                m_keys[static_cast<int>(event.key.code)] = true;
            m_activity = true;
            break;

        case sf::Event::KeyReleased:
            if (event.key.code != sf::Keyboard::KeyCount)
                m_keys[static_cast<int>(event.key.code)] = false;
            break;

        case sf::Event::MouseButtonPressed:
            m_mouse[static_cast<int>(event.mouseButton.button)] = true;
            m_activity = true;
            break;

        case sf::Event::MouseButtonReleased:
            m_mouse[static_cast<int>(event.mouseButton.button)] = false;
            break;

        case sf::Event::MouseMoved:
            m_mousePosition = Vec2(static_cast<float>(event.mouseMove.x),
                                   static_cast<float>(event.mouseMove.y));
            break;

        case sf::Event::MouseWheelScrolled:
            m_wheelDelta += event.mouseWheelScroll.delta;
            break;

        case sf::Event::JoystickButtonPressed:
            if (event.joystickButton.button < 32)
                m_gamepad[event.joystickButton.button] = true;
            m_activity = true;
            break;

        case sf::Event::JoystickButtonReleased:
            if (event.joystickButton.button < 32)
                m_gamepad[event.joystickButton.button] = false;
            break;

        case sf::Event::TouchBegan:
        case sf::Event::TouchMoved:
        case sf::Event::TouchEnded:
            m_activity = true;
            break;

        case sf::Event::TextEntered:
            if (event.text.unicode >= 32 && event.text.unicode < 127)
                m_textInput += static_cast<char>(event.text.unicode);
            break;

        default:
            break;
    }
}

void InputManager::endFrame()
{
    // Snapshot action states and compute edges.
    for (const auto& kv : m_bindings)
    {
        const std::string& action = kv.first;
        bool down = false;
        for (const Binding& b : kv.second)
            if (bindingDown(b)) { down = true; break; }

        m_prev[action] = m_cur.count(action) ? m_cur[action] : false;
        m_cur[action] = down;
    }

    m_wheelDelta = 0.f;
    m_textInput.clear();
    m_activity = false;

    sf::Joystick::update();
}

bool InputManager::bindingDown(const Binding& b) const
{
    switch (b.kind)
    {
        case Binding::Kind::Key:
            return m_keys[b.code];
        case Binding::Kind::MouseButton:
            return m_mouse[b.code];
        case Binding::Kind::GamepadButton:
        {
            if (!sf::Joystick::isConnected(0)) return false;
            return sf::Joystick::isButtonPressed(0, static_cast<unsigned int>(b.code));
        }
        case Binding::Kind::Virtual:
            return m_virtualPad && m_virtualPad->buttonDown(static_cast<VirtualButton>(b.code));
    }
    return false;
}

bool InputManager::isDown(const std::string& action) const
{
    auto it = m_cur.find(action);
    return it != m_cur.end() && it->second;
}

bool InputManager::pressed(const std::string& action) const
{
    const bool cur = isDown(action);
    auto it = m_prev.find(action);
    const bool prev = it != m_prev.end() && it->second;
    return cur && !prev;
}

bool InputManager::released(const std::string& action) const
{
    const bool cur = isDown(action);
    auto it = m_prev.find(action);
    const bool prev = it != m_prev.end() && it->second;
    return !cur && prev;
}

float InputManager::axis(const std::string& negative, const std::string& positive) const
{
    float v = 0.f;
    if (isDown(negative)) v -= 1.f;
    if (isDown(positive)) v += 1.f;
    return v;
}

Vec2 InputManager::stick() const
{
    if (m_virtualPad && m_virtualPad->enabled())
    {
        const Vec2 s = m_virtualPad->stick();
        if (lengthSquared(s) > 0.f) return s;
    }

    if (sf::Joystick::isConnected(0))
    {
        float x = sf::Joystick::getAxisPosition(0, sf::Joystick::X) / 100.f;
        float y = sf::Joystick::getAxisPosition(0, sf::Joystick::Y) / 100.f;
        if (std::fabs(x) < 0.2f) x = 0.f;
        if (std::fabs(y) < 0.2f) y = 0.f;
        return Vec2(x, y);
    }
    return Vec2(0.f, 0.f);
}

bool InputManager::anyActivity() const
{
    return m_activity;
}

} // namespace boil2d
