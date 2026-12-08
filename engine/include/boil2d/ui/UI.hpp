////////////////////////////////////////////////////////////
// boil2d — UI
// Immediate-ish widget toolkit for game menus and HUDs:
// Theme, Label, Button, Toggle, Slider, ProgressBar, Panel
// and a keyboard/touch-navigable Menu. All drawing happens
// in the screen-space gui view.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_UI_UI_HPP
#define BOIL2D_UI_UI_HPP

#include <boil2d/core/Math.hpp>

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Text.hpp>

#include <functional>
#include <string>
#include <vector>

namespace boil2d
{

class InputManager;

namespace ui
{

// ------------------------------------------------------------------ theme
struct Theme
{
    const sf::Font* font = nullptr;
    unsigned int charSize = 20;

    sf::Color textColor{235, 235, 245};
    sf::Color textColorDim{150, 152, 165};
    sf::Color accent{120, 180, 255};
    sf::Color panel{20, 22, 32, 205};
    sf::Color button{46, 52, 74, 235};
    sf::Color buttonHover{72, 84, 126, 235};
    sf::Color buttonPressed{30, 34, 52, 235};
    sf::Color outline{90, 96, 124};
    sf::Color sliderTrack{52, 56, 76};
    float padding = 12.f;
    float itemSpacing = 10.f;
    float outlineThickness = 1.5f;
};

// ------------------------------------------------------------------ widget
class Widget
{
public:
    virtual ~Widget() = default;

    Vec2 position{0.f, 0.f};
    Vec2 size{200.f, 44.f};
    bool visible = true;
    std::string id;

    virtual void draw(sf::RenderTarget& target, const Theme& theme) const = 0;

    /// Pointer interaction. `pos` in screen coordinates.
    /// Returns true if the widget consumed the pointer.
    virtual bool onPointer(const Vec2& pos, bool pressed, bool released, bool down);

    bool contains(const Vec2& p) const;
    Rect bounds() const { return Rect(position, size); }

protected:
    bool m_hovered = false;
    bool m_pressedHere = false;
};

// ------------------------------------------------------------------ label
class Label : public Widget
{
public:
    Label() { size = Vec2(0.f, 0.f); }
    explicit Label(const std::string& text) : m_text(text) {}

    void setText(const std::string& text) { m_text = text; }
    const std::string& text() const { return m_text; }

    /// "left" | "center" | "right" relative to `position.x`.
    void setAlign(const std::string& align) { m_align = align; }
    void setColor(const sf::Color& color) { m_color = color; m_hasColor = true; }
    void setCharSize(unsigned int size) { m_charSize = size; m_hasCharSize = true; }

    void draw(sf::RenderTarget& target, const Theme& theme) const override;

private:
    std::string m_text;
    std::string m_align = "left";
    sf::Color m_color;
    bool m_hasColor = false;
    unsigned int m_charSize = 0;
    bool m_hasCharSize = false;
};

// ------------------------------------------------------------------ button
class Button : public Widget
{
public:
    Button() = default;
    Button(const std::string& label, std::function<void()> onClick = nullptr)
    : m_label(label), m_onClick(std::move(onClick)) {}

    void setLabel(const std::string& label) { m_label = label; }
    void setOnClick(std::function<void()> cb) { m_onClick = std::move(cb); }

    bool onPointer(const Vec2& pos, bool pressed, bool released, bool down) override;
    void draw(sf::RenderTarget& target, const Theme& theme) const override;

private:
    std::string m_label;
    std::function<void()> m_onClick;
};

// ------------------------------------------------------------------ toggle
class Toggle : public Widget
{
public:
    Toggle() = default;
    Toggle(const std::string& label, bool value = false,
           std::function<void(bool)> onChange = nullptr)
    : m_label(label), m_value(value), m_onChange(std::move(onChange)) {}

    bool value() const { return m_value; }
    void setValue(bool v) { m_value = v; }

    bool onPointer(const Vec2& pos, bool pressed, bool released, bool down) override;
    void draw(sf::RenderTarget& target, const Theme& theme) const override;

private:
    std::string m_label;
    bool m_value = false;
    std::function<void(bool)> m_onChange;
};

// ------------------------------------------------------------------ slider
class Slider : public Widget
{
public:
    Slider() = default;
    Slider(const std::string& label, float value = 0.5f,
           std::function<void(float)> onChange = nullptr)
    : m_label(label), m_value(clamp(value, 0.f, 1.f)), m_onChange(std::move(onChange))
    {
        size = Vec2(280.f, 44.f);
    }

    float value() const { return m_value; }
    void setValue(float v) { m_value = clamp(v, 0.f, 1.f); }
    /// Display scale, e.g. 100 for "volume 0..100".
    void setDisplayScale(float scale) { m_displayScale = scale; }

    bool onPointer(const Vec2& pos, bool pressed, bool released, bool down) override;
    void draw(sf::RenderTarget& target, const Theme& theme) const override;

private:
    std::string m_label;
    float m_value = 0.5f;
    float m_displayScale = 1.f;
    std::function<void(float)> m_onChange;
};

// ------------------------------------------------------------------ progress
class ProgressBar : public Widget
{
public:
    ProgressBar() { size = Vec2(240.f, 18.f); }

    void setValue(float v) { m_value = clamp(v, 0.f, 1.f); }
    float value() const { return m_value; }
    void setFillColor(const sf::Color& c) { m_fill = c; }

    void draw(sf::RenderTarget& target, const Theme& theme) const override;

private:
    float m_value = 0.f;
    sf::Color m_fill{120, 200, 120};
};

// ------------------------------------------------------------------ panel
class Panel : public Widget
{
public:
    void draw(sf::RenderTarget& target, const Theme& theme) const override;
};

// ------------------------------------------------------------------ menu
/// Vertical menu with keyboard/gamepad/touch navigation.
class Menu
{
public:
    struct Item
    {
        std::string label;
        std::function<void()> action;
        bool enabled = true;
    };

    void addItem(const std::string& label, std::function<void()> action);
    void clearItems() { m_items.clear(); m_selected = 0; }

    void setPosition(const Vec2& pos) { m_position = pos; }
    void setItemSize(const Vec2& size) { m_itemSize = size; }
    void setSpacing(float spacing) { m_spacing = spacing; }
    void setWrap(bool wrap) { m_wrap = wrap; }
    void setSelected(int index);

    int selected() const { return m_selected; }
    int itemCount() const { return static_cast<int>(m_items.size()); }

    /// Keyboard/gamepad navigation via input actions "up", "down", "confirm".
    /// Also handles direct pointer selection+activation.
    void update(float dt, InputManager& input);
    bool onPointer(const Vec2& pos, bool pressed, bool released, bool down);

    void draw(sf::RenderTarget& target, const Theme& theme) const;

private:
    Rect itemRect(int index) const;

    std::vector<Item> m_items;
    Vec2 m_position{0.f, 0.f};
    Vec2 m_itemSize{280.f, 52.f};
    float m_spacing = 10.f;
    int m_selected = 0;
    bool m_wrap = true;
    float m_pulse = 0.f;
};

} // namespace ui
} // namespace boil2d

#endif // BOIL2D_UI_UI_HPP
