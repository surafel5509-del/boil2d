////////////////////////////////////////////////////////////
// boil2d demo — level construction
// Spawns entities from a TileMap's object layer and wires
// gameplay behaviors.
////////////////////////////////////////////////////////////
#ifndef GAME_LEVEL_HPP
#define GAME_LEVEL_HPP

#include <boil2d/boil2d.hpp>

#include <memory>

namespace game
{

struct GameData;

struct LevelInfo
{
    bool loaded = false;
    boil2d::Vec2 playerSpawn{64.f, 64.f};
    boil2d::Rect bounds;                 // world bounds for the camera
    int coinCount = 0;
};

/// Attach a tilemap to the scene, generate collision and spawn
/// all entities described in its object layers.
LevelInfo buildLevel(boil2d::Scene& scene, const std::string& path, GameData& data);

} // namespace game

#endif // GAME_LEVEL_HPP
