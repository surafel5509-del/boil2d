////////////////////////////////////////////////////////////
// boil2d — Context
// Small bundle of shared services handed to game states and
// scenes so nothing needs global singletons.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_CORE_CONTEXT_HPP
#define BOIL2D_CORE_CONTEXT_HPP

#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/View.hpp>

namespace boil2d
{

class AudioManager;
class Config;
class Engine;
class InputManager;
class Resources;

struct Context
{
    Engine* engine = nullptr;
    sf::RenderWindow* window = nullptr;
    Config* config = nullptr;
    Resources* resources = nullptr;
    InputManager* input = nullptr;
    AudioManager* audio = nullptr;
    sf::View* guiView = nullptr;   // screen-space view for UI
};

} // namespace boil2d

#endif // BOIL2D_CORE_CONTEXT_HPP
