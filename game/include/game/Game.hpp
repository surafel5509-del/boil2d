////////////////////////////////////////////////////////////
// NEON HOP — demo game for the boil2d engine
// Global game state ids and shared session data.
////////////////////////////////////////////////////////////
#ifndef GAME_GAME_HPP
#define GAME_GAME_HPP

#include <string>

namespace game
{

enum StateID
{
    StateTitle = 1,
    StateSettings,
    StatePlay,
    StatePause,
    StateGameOver
};

/// Session data shared between states.
struct GameData
{
    int score = 0;
    int coins = 0;
    int lives = 3;
    bool victory = false;
    std::string levelPath = "levels/level1.json";
};

/// Build the engine, register states and run. Returns process exit code.
int runGame();

} // namespace game

#endif // GAME_GAME_HPP
