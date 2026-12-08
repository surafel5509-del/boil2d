////////////////////////////////////////////////////////////
// boil2d demo — procedural placeholder art
// Generates clean pixel-art style textures at startup so the
// demo runs from a fresh clone without binary art assets.
// Replace with real files via Resources::texture() when ready.
////////////////////////////////////////////////////////////
#ifndef GAME_PLACEHOLDERART_HPP
#define GAME_PLACEHOLDERART_HPP

namespace boil2d
{
class Resources;
}

namespace game
{

/// Register all procedural textures into the resource cache.
void buildPlaceholderArt(boil2d::Resources& resources);

/// Register synthesized sound effects ("sfx/...") into the resource cache.
void buildPlaceholderAudio(boil2d::Resources& resources);

} // namespace game

#endif // GAME_PLACEHOLDERART_HPP
