////////////////////////////////////////////////////////////
// boil2d — umbrella header
// Include this to get the whole engine.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_BOIL2D_HPP
#define BOIL2D_BOIL2D_HPP

#define BOIL2D_VERSION_MAJOR 1
#define BOIL2D_VERSION_MINOR 0
#define BOIL2D_VERSION_PATCH 0
#define BOIL2D_VERSION_STRING "1.0.0"

#include <boil2d/core/Config.hpp>
#include <boil2d/core/Context.hpp>
#include <boil2d/core/Engine.hpp>
#include <boil2d/core/File.hpp>
#include <boil2d/core/Logger.hpp>
#include <boil2d/core/Math.hpp>
#include <boil2d/core/StateStack.hpp>
#include <boil2d/core/Time.hpp>

#include <boil2d/audio/Audio.hpp>
#include <boil2d/resources/Resources.hpp>

#include <boil2d/input/Gestures.hpp>
#include <boil2d/input/Input.hpp>
#include <boil2d/input/VirtualPad.hpp>

#include <boil2d/graphics/Animation.hpp>
#include <boil2d/graphics/Camera.hpp>
#include <boil2d/graphics/DebugDraw.hpp>
#include <boil2d/graphics/Particles.hpp>
#include <boil2d/graphics/TileMap.hpp>
#include <boil2d/graphics/Transition.hpp>

#include <boil2d/physics/Physics.hpp>

#include <boil2d/scene/Components.hpp>
#include <boil2d/scene/Scene.hpp>

#include <boil2d/platform/Platform.hpp>

#endif // BOIL2D_BOIL2D_HPP
