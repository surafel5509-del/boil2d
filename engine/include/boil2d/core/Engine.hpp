////////////////////////////////////////////////////////////
// boil2d — Engine
// The application shell: window creation, shared services,
// event pump and a fixed-timestep loop with render
// interpolation (classic "Fix Your Timestep" model).
//
//   Engine engine({.title = "My Game"});
//   engine.states().registerFactory(...);
//   engine.states().push(StateID::Title);
//   return engine.run();
////////////////////////////////////////////////////////////
#ifndef BOIL2D_CORE_ENGINE_HPP
#define BOIL2D_CORE_ENGINE_HPP

#include <boil2d/audio/Audio.hpp>
#include <boil2d/core/Config.hpp>
#include <boil2d/core/Context.hpp>
#include <boil2d/core/StateStack.hpp>
#include <boil2d/input/Gestures.hpp>
#include <boil2d/input/Input.hpp>
#include <boil2d/input/VirtualPad.hpp>
#include <boil2d/resources/Resources.hpp>

#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Text.hpp>

#include <string>

namespace boil2d
{

class Engine
{
public:
    struct Options
    {
        std::string title = "boil2d";
        std::string configPath = "config.json";
        unsigned int defaultWidth = 960;
        unsigned int defaultHeight = 540;
        int fixedFps = 60;
    };

    Engine();
    explicit Engine(const Options& options);
    ~Engine();

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    /// Register state factories, push the first state, then run.
    int run();

    void quit() { m_running = false; }

    // -------------------------------------------------- services
    Context& context() { return m_context; }
    StateStack& states() { return m_stateStack; }
    sf::RenderWindow& window() { return m_window; }
    Config& config() { return m_config; }
    Resources& resources() { return m_resources; }
    InputManager& input() { return m_input; }
    AudioManager& audio() { return m_audio; }
    VirtualPad& virtualPad() { return m_virtualPad; }
    GestureDetector& gestures() { return m_gestures; }

    // -------------------------------------------------- loop info
    float fixedDt() const { return m_fixedDt; }
    double alpha() const { return m_alpha; }
    float fps() const { return m_fps; }
    bool paused() const { return m_paused; }

    void setShowFps(bool show) { m_showFps = show; }

private:
    void processEvents();
    void applyWindowConfig();
    void updateFps(float frameSeconds);

    Options m_options;

    sf::RenderWindow m_window;
    sf::View m_guiView;

    Config m_config;
    Resources m_resources;
    InputManager m_input;
    AudioManager m_audio;
    VirtualPad m_virtualPad;
    GestureDetector m_gestures;
    Context m_context;
    StateStack m_stateStack;

    bool m_running = true;
    bool m_paused = false;
    bool m_pauseOnFocusLoss = false;

    float m_fixedDt = 1.f / 60.f;
    double m_alpha = 0.0;
    float m_maxFrameTime = 0.25f;

    // fps metering
    bool m_showFps = false;
    float m_fps = 0.f;
    float m_fpsAccumulator = 0.f;
    int m_fpsFrames = 0;
    sf::Text m_fpsText;
};

} // namespace boil2d

#endif // BOIL2D_CORE_ENGINE_HPP
