#include <boil2d/core/Engine.hpp>
#include <boil2d/core/Logger.hpp>
#include <boil2d/core/Time.hpp>
#include <boil2d/platform/Platform.hpp>

#include <SFML/Window/Event.hpp>

#include <algorithm>

namespace boil2d
{

Engine::Engine()
: Engine(Options())
{
}

Engine::Engine(const Options& options)
: m_options(options)
, m_audio(m_resources)
, m_stateStack(m_context)
{
    // ---------------------------------------------------------- config
    m_config.load(m_options.configPath);
    Logger::setLevel(m_config.getBool("debug/verbose", false) ? LogLevel::Debug : LogLevel::Info);
    Logger::setFile(m_config.getString("debug/log_file", ""));

    const int fixedFps = std::max(30, m_config.getInt("engine/fixed_fps", m_options.fixedFps));
    m_fixedDt = 1.f / static_cast<float>(fixedFps);
    m_maxFrameTime = m_config.getFloat("engine/max_frame_time", 0.25f);

    // ---------------------------------------------------------- window
    applyWindowConfig();

    // ---------------------------------------------------------- services
    m_resources.setBasePath(m_config.getString("engine/asset_base", ""));

    m_input.bindFromConfig(m_config);

    m_audio.setMasterVolume(m_config.getFloat("audio/master", 100.f));
    m_audio.setMusicVolume(m_config.getFloat("audio/music", 70.f));
    m_audio.setSfxVolume(m_config.getFloat("audio/sfx", 90.f));
    m_audio.setMuted(m_config.getBool("audio/mute", false));

    m_virtualPad.configure(m_config, m_resources);
    m_input.setVirtualPad(&m_virtualPad);

#ifdef SFML_SYSTEM_ANDROID
    const bool defaultPauseOnFocusLoss = true;
    // Touch devices always show the pad unless explicitly disabled.
    m_virtualPad.setEnabled(m_config.getBool("input/virtual_pad/enabled", true));
#else
    const bool defaultPauseOnFocusLoss = false;
    m_virtualPad.setEnabled(m_config.getBool("input/virtual_pad/enabled", false));
#endif
    m_pauseOnFocusLoss = m_config.getBool("engine/pause_on_focus_loss", defaultPauseOnFocusLoss);
    m_showFps = m_config.getBool("debug/show_fps", false);

    m_fpsText.setFont(m_resources.font(m_config.getString("debug/font", "fonts/minecraftia_8.ttf")));
    m_fpsText.setCharacterSize(16);
    m_fpsText.setFillColor(sf::Color(120, 255, 120, 220));
    m_fpsText.setPosition(10.f, 8.f);

    // ---------------------------------------------------------- context
    m_guiView = m_window.getDefaultView();
    m_context.engine = this;
    m_context.window = &m_window;
    m_context.config = &m_config;
    m_context.resources = &m_resources;
    m_context.input = &m_input;
    m_context.audio = &m_audio;
    m_context.guiView = &m_guiView;

    Logger::info("boil2d engine initialized (" +
                 std::to_string(m_window.getSize().x) + "x" +
                 std::to_string(m_window.getSize().y) + ", fixed " +
                 std::to_string(fixedFps) + " Hz)");

    // Mobile: don't let the screen sleep mid-game (no-op on desktop).
    platform::keepScreenOn(true);
}

Engine::~Engine() = default;

void Engine::applyWindowConfig()
{
    const unsigned int width = static_cast<unsigned int>(
        m_config.getInt("window/width", static_cast<int>(m_options.defaultWidth)));
    const unsigned int height = static_cast<unsigned int>(
        m_config.getInt("window/height", static_cast<int>(m_options.defaultHeight)));
    const bool fullscreen = m_config.getBool("window/fullscreen", false);
    const bool vsync = m_config.getBool("window/vsync", true);
    const int fpsLimit = m_config.getInt("window/fps_limit", 60);
    const bool resizable = m_config.getBool("window/resizable", false);

    const std::string title = m_config.getString("window/title", m_options.title);

    sf::Uint32 style = sf::Style::Titlebar | sf::Style::Close;
    if (resizable) style |= sf::Style::Resize;
    if (fullscreen)
        m_window.create(sf::VideoMode::getDesktopMode(), title, sf::Style::Fullscreen);
    else
        m_window.create(sf::VideoMode(width, height), title, style);

    m_window.setVerticalSyncEnabled(vsync);
    if (!vsync && fpsLimit > 0) m_window.setFramerateLimit(static_cast<unsigned int>(fpsLimit));
    m_window.setKeyRepeatEnabled(false);
}

int Engine::run()
{
    FrameClock clock;
    float accumulator = 0.f;

    while (m_running && m_window.isOpen())
    {
        const float frameTime = std::min(clock.restart(), m_maxFrameTime);

        processEvents();
        if (!m_running) break;

        m_gestures.update(frameTime);
        m_audio.update(frameTime);
        m_virtualPad.update();

        if (!m_paused)
        {
            accumulator += frameTime;
            while (accumulator >= m_fixedDt)
            {
                m_stateStack.update(m_fixedDt);
                accumulator -= m_fixedDt;
                if (!m_running) break;
            }
        }
        m_alpha = m_paused ? 1.0 : static_cast<double>(accumulator / m_fixedDt);

        // ---------------------------------------------------------- render
        m_window.clear(sf::Color(18, 18, 24));
        m_stateStack.render(m_alpha);

        // Screen-space layer: virtual gamepad + debug meters.
        m_window.setView(m_guiView);
        m_virtualPad.draw(m_window);
        if (m_showFps)
        {
            m_fpsText.setString(std::to_string(static_cast<int>(m_fps + 0.5f)) + " fps");
            m_window.draw(m_fpsText);
        }
        m_window.display();

        updateFps(frameTime);

        // Commit per-frame input edges AFTER rendering so pressed()/released()
        // stay stable for the whole frame.
        m_input.endFrame();
        m_gestures.endFrame();
    }

    Logger::info("boil2d engine shutting down");
    return 0;
}

void Engine::processEvents()
{
    sf::Event event;
    while (m_window.pollEvent(event))
    {
        // Engine-level handling first.
        switch (event.type)
        {
            case sf::Event::Closed:
                m_running = false;
                m_window.close();
                return;

            case sf::Event::Resized:
                m_guiView = m_window.getDefaultView();
                break;

            case sf::Event::LostFocus:
                if (m_pauseOnFocusLoss && !m_paused)
                {
                    m_paused = true;
                    m_stateStack.onPause();
                    m_audio.pauseMusic();
                }
                break;

            case sf::Event::GainedFocus:
                if (m_paused)
                {
                    m_paused = false;
                    m_stateStack.onResume();
                    m_audio.resumeMusic();
                }
                break;

            default:
                break;
        }

        // Services.
        m_input.handleEvent(event);
        m_virtualPad.handleEvent(event, m_window);
        m_gestures.handleEvent(event);

        // Game states.
        m_stateStack.handleEvent(event);
    }
}

void Engine::updateFps(float frameSeconds)
{
    if (frameSeconds <= 0.f) return;

    m_fpsAccumulator += frameSeconds;
    ++m_fpsFrames;
    if (m_fpsAccumulator >= 0.5f)
    {
        m_fps = static_cast<float>(m_fpsFrames) / m_fpsAccumulator;
        m_fpsAccumulator = 0.f;
        m_fpsFrames = 0;
    }
}

} // namespace boil2d
