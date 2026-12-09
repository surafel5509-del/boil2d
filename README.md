# boil2d — a professional 2D game engine for desktop & Android

[![Android APK](https://github.com/surafel5509-del/boil2d/actions/workflows/android.yml/badge.svg)](https://github.com/surafel5509-del/boil2d/actions/workflows/android.yml)

**boil2d** started as a C++ boilerplate for building custom 2D game engines. It is
now a complete, batteries-included 2D game engine built on **SFML 2.6** and
**Box2D 2.4**, shipping with a polished demo game (**NEON HOP**) and a ready-made
**Android** project for mobile releases.

```
┌─────────────────────────────────────────────────────────────┐
│  your game (states, behaviors, levels)                      │
├─────────────────────────────────────────────────────────────┤
│  boil2d engine                                              │
│  core · input · graphics · physics · audio · ui · scene     │
├─────────────────────────────────────────────────────────────┤
│  SFML 2.6 (window/GL/audio/input)   Box2D 2.4 (physics)     │
├─────────────────────────────────────────────────────────────┤
│  Windows · Linux · macOS · Android (NDK / Gradle project)   │
└─────────────────────────────────────────────────────────────┘
```

---

## Feature highlights

**Core**
- Fixed-timestep game loop with render interpolation (smooth 60/120 Hz rendering,
  deterministic simulation at any framerate)
- State stack with deferred push/pop/replace, overlay (translucent) states and
  lifecycle hooks (`onActivate`, `onCover`, `onPause`, `onResume`, …)
- JSON configuration with slash-path keys (`window/width`), typed accessors and
  Android APK-asset-safe file loading
- Leveled logging (console + optional file), timers, easing library, seeded RNG

**Input**
- Action-based bindings (`"jump"` ← Space / gamepad A / virtual button), configured
  from `config.json`
- On-screen **virtual gamepad**: floating analog stick + labeled action buttons,
  multi-touch, mouse emulation for desktop testing
- Gesture detector: tap, double tap, long press, swipe, pinch
- Keyboard, mouse and gamepad raw access; per-frame pressed/released edges that
  are safe across multiple fixed updates

**Graphics**
- Camera with smooth follow, zoom, bounds clamping and trauma-based screen shake
- Tile maps: JSON format, char-map editing, parallax layers, object layers,
  auto-generated merged collision bodies
- Sprite sheets + frame animations (loop, ping-pong, speed control, finish events)
- Pooled particle system: emitters, bursts, velocity cones, gravity, color/size
  over lifetime, additive blending
- Screen transitions (fade/slide with easing) + impact flashes
- Complete Box2D debug renderer (shapes, joints, centers of mass, translucency)

**Physics**
- Box2D wrapper with pixel-space authoring (`pixelsPerMeter` ratio)
- Contact begin/end events routed to entities and behaviors
- Raycasts, point queries, body factories (boxes, circles, sensors, filters)

**Scene / gameplay**
- Entities + components (`Transform`, `Sprite`, `Animator`, `PhysicsBody`,
  `ParticleEmitter`, `Behavior`) with interpolation-ready transforms
- Scene with z-sorted rendering, deferred entity destruction, contact dispatch
- Subclass `boil2d::Behavior` for game logic — the demo's player controller
  (coyote time, jump buffering, squash & stretch) is ~100 lines

**Audio**
- SFX voice pool with stealing, streaming music with fades, master/music/sfx
  volume buses, mute

**UI**
- Themeable widgets: Label, Button, Toggle, Slider, ProgressBar, Panel
- Keyboard/gamepad/touch-navigable Menu

**Mobile**
- Complete Android Studio/Gradle project (`android/`) using SFML's native
  activity — same game code, same assets, same config as desktop
- Virtual gamepad auto-enabled, lifecycle pause/resume, vibrate helper,
  immersive fullscreen landscape

---

## Quick start (desktop)

Requirements: a C++17 compiler, **SFML 2.6** (`libsfml-dev`) and **Box2D 2.4**
(`libbox2d-dev`).

```bash
# Debian/Ubuntu
sudo apt install g++ libsfml-dev libbox2d-dev cmake

# build & run the demo game
./go.sh

# or, individual steps
./build.sh check    # compile-check every translation unit
./build.sh test     # run the headless engine-core test suite
./build.sh game     # build bin/neonhop

# or with CMake
cmake -B build && cmake --build build -j
./build/neonhop
```

`./build.sh check` and `./build.sh test` don't need SFML installed — they fetch
headers into `deps/` automatically and link tests against tiny SFML stubs, so
they work on CI without a GPU.

### Controls (NEON HOP)

| Action | Keyboard | Gamepad | Touch |
|---|---|---|---|
| Move | A / D or arrows | left stick / d-pad | left-half virtual stick |
| Jump | Space / W / ↑ | A | **A** button |
| Attack / fire | J / X | X | **B** button |
| Pause | Esc / P | Start | menu button |
| Physics debug | F3 | | |

Menus: arrows + Enter, or tap.

---

## Project layout

```
engine/            the engine (include/boil2d/**, src/**)
game/              NEON HOP demo game built on the engine
tests/             headless engine-core tests + SFML stubs
android/           complete Android (Gradle + NDK) project
resource/          fonts, levels, sprites (shared desktop/Android)
lib/jsoncpp/       vendored jsoncpp (from the original starter)
docs/              architecture & Android guides
tools/             level generator, asset helpers
build.sh           build driver (check / test / game)
go.sh              build + run the demo
CMakeLists.txt     desktop build (also builds tests)
config.json        engine + game configuration
```

---

## Writing your own game

```cpp
#include <boil2d/boil2d.hpp>

enum MyStates { Menu = 1, Play };

class PlayState : public boil2d::State {
public:
    PlayState(boil2d::StateStack& stack, boil2d::Context& ctx)
    : State(stack, ctx)
    {
        m_scene = std::make_unique<boil2d::Scene>(ctx);
        // build entities, load a TileMap, spawn behaviors...
    }

    bool handleEvent(const sf::Event& e) override { return false; }

    bool update(float dt) override
    {
        m_scene->update(dt);          // fixed-step, interpolated rendering
        m_camera.follow(m_target, 0.2f, dt);
        return true;
    }

    void render(double alpha) override
    {
        m_camera.apply(*context().window, alpha);
        m_scene->setRenderOrigin(m_camera.center());
        m_scene->render(*context().window, alpha);
    }

private:
    std::unique_ptr<boil2d::Scene> m_scene;
    boil2d::Camera m_camera;
    boil2d::Vec2 m_target;
};

int main()
{
    boil2d::Engine engine({.title = "My Game"});
    engine.states().registerFactory(Play, [](auto& s, auto& c) {
        return std::make_unique<PlayState>(s, c);
    });
    engine.states().push(Play);
    return engine.run();
}
```

Game logic lives in behaviors:

```cpp
class Enemy : public boil2d::Behavior {
    void onUpdate(float dt) override { /* patrol, AI, ... */ }
    void onCollision(const boil2d::ContactInfo& info, bool began) override { /* ... */ }
};
```

See `game/src/` for a complete example: five states, six behaviors, a tile-map
level, HUD, settings screen, procedural art and audio.

---

## Configuration

`config.json` (also packaged into the APK) drives the engine:

```jsonc
{
  "window":  { "width": 960, "height": 540, "fullscreen": false, "vsync": true },
  "engine":  { "fixed_fps": 60, "asset_base": "resource/", "pause_on_focus_loss": true },
  "audio":   { "master": 100, "music": 70, "sfx": 90 },
  "input":   { "actions": { "jump": { "keys": ["Space"], "virtual": "A" } },
               "virtual_pad": { "buttons": [...] } },
  "debug":   { "show_fps": false, "verbose": false }
}
```

---

## Android

A complete Gradle + NDK project lives in `android/`. One-time setup builds the
SFML Android SDK into your NDK; afterwards:

```bash
cd android && gradle assembleDebug
```

Full instructions (NDK, SFML build, ABIs, debugging, asset pipeline):
**[docs/ANDROID.md](docs/ANDROID.md)**

### Continuous integration

Every push/PR builds the APK on **GitHub Actions**
([`.github/workflows/android.yml`](.github/workflows/android.yml)): it builds
SFML for Android (3 ABIs, cached), assembles the APK with Gradle, and uploads
it as the `neon-hop-debug-apk` artifact — plus a fast engine-core test job.
The same workflow can be triggered manually from the Actions tab.

---

## Tests

```bash
./build.sh test
# 156 checks, 0 failures
```

The suite covers math/easing, timers, JSON config, the state stack, the particle
simulation, animation timing and the physics wrapper (contacts, raycasts,
queries, unit conversions) — see `tests/smoke_tests.cpp`.

## Documentation

- **[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)** — engine design, update
  order, interpolation model, level format
- **[docs/ANDROID.md](docs/ANDROID.md)** — mobile build pipeline

## History

boil2d began as a starter kit (SFML + Box2D, a couple of states, a config file).
Every item on its original roadmap — menu system, App/Engine class, state stack,
resource loading, full debug draw, generic gameplay helpers, level layer — is now
implemented in `engine/`, with the demo game showing how the pieces fit together.
