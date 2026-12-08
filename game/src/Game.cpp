#include <game/Game.hpp>
#include <game/PlaceholderArt.hpp>
#include <game/States.hpp>

#include <boil2d/boil2d.hpp>

namespace game
{

int runGame()
{
    using namespace boil2d;

    Engine::Options options;
    options.title = "NEON HOP";
    options.configPath = "config.json";
    options.defaultWidth = 960;
    options.defaultHeight = 540;

    Engine engine(options);

    // Procedural art & audio so the demo is self-contained.
    buildPlaceholderArt(engine.resources());
    buildPlaceholderAudio(engine.resources());

    auto data = std::make_shared<GameData>();

    engine.states().registerFactory(StateTitle,
        [data](StateStack& stack, Context& ctx)
        {
            return std::make_unique<TitleState>(stack, ctx, data);
        });
    engine.states().registerFactory(StateSettings,
        [data](StateStack& stack, Context& ctx)
        {
            return std::make_unique<SettingsState>(stack, ctx);
        });
    engine.states().registerFactory(StatePlay,
        [data](StateStack& stack, Context& ctx)
        {
            return std::make_unique<PlayState>(stack, ctx, data);
        });
    engine.states().registerFactory(StatePause,
        [data](StateStack& stack, Context& ctx)
        {
            return std::make_unique<PauseState>(stack, ctx);
        });
    engine.states().registerFactory(StateGameOver,
        [data](StateStack& stack, Context& ctx)
        {
            return std::make_unique<GameOverState>(stack, ctx, data);
        });

    engine.states().push(StateTitle);
    return engine.run();
}

} // namespace game
