# boil2d architecture

This document describes how the engine is organized and why. For API examples
see the README; for the demo game see `game/src/`.

## 1. Layering

```
game/            states, behaviors, levels          (your code)
engine/          boil2d::Engine, Scene, systems     (this repo)
SFML + Box2D     platform + physics backends
```

Everything in `engine/` lives in namespace `boil2d` and includes headers as
`<boil2d/core/Engine.hpp>` etc. `engine/include/boil2d/boil2d.hpp` pulls in the
whole engine.

## 2. The loop: fixed timestep + interpolation

`Engine::run()` implements the classic *Fix Your Timestep* model:

```
frameTime = min(clock.restart(), 0.25s)      # clamp huge stalls
accumulator += frameTime
while accumulator >= FIXED_DT:               # e.g. 1/60
    states.update(FIXED_DT)                  # deterministic simulation
    accumulator -= FIXED_DT
alpha = accumulator / FIXED_DT               # 0..1 render interpolation
states.render(alpha)
```

Consequences:

- Simulation behaves identically at 30, 60, 144 Hz or with frame drops.
- Rendering is silky: `Transform` stores `prevPosition`/`position` (snapshotted
  once per fixed update) and sprites draw at `lerp(prev, current, alpha)`.
- Physics steps exactly `FIXED_DT` per iteration — Box2D stays stable.

## 3. State stack

`StateStack` owns a stack of `State`s with **deferred** mutations (you can
`push`/`pop`/`replace` from inside `update` or a UI callback).

| Method | Meaning |
|---|---|
| `bool handleEvent(e)` | return true = consumed (stops propagation downward) |
| `bool update(dt)` | return false = block updates of states below (pause menus) |
| `void render(alpha)` | drawn bottom-up over the visible slice of the stack |
| `bool isTranslucent()` | overlay states (pause, settings) render above the state below |
| `onActivate/onDeactivate/onCover/onReveal` | stack lifecycle |
| `onPause/onResume` | app focus lifecycle (Android backgrounding) |

Rendering finds the top-most **opaque** state and draws from there upward — a
full-screen `TitleState` hides everything below; a translucent `PauseState`
draws *over* live gameplay.

States are created through factories (`registerFactory(id, fn)`) so ids are
plain ints and states can be replaced/restarted cheaply.

## 4. Context & services

`Context` is a small struct passed to every state and scene: `window`, `config`,
`resources`, `input`, `audio`, `guiView`, `engine`. No global singletons —
multiple windows/tests are possible.

- **Resources** — typed caches (`texture`, `font`, `soundBuffer`) keyed by path,
  `embedTexture`/`embedSoundBuffer` for procedural assets. All file access goes
  through `sf::FileInputStream`, which reads APK assets on Android, so the same
  paths work everywhere (`engine/asset_base` prefixes them).
- **AudioManager** — fixed voice pool (24) with stealing, streaming music with
  fade in/out, three volume buses + mute.
- **Config** — JSON with slash-path keys and defaults on every getter.

## 5. Input model

Bindings map **named actions** to devices:

```json
"jump": { "keys": ["Space", "W"], "gamepad": [0], "virtual": "A" }
```

`InputManager::pressed("jump")` is a per-rendered-frame edge, computed in
`endFrame()` *after* rendering — so one tap can't be consumed by two fixed
updates, and menus/buttons never miss clicks.

The **VirtualPad** (floating stick + buttons) feeds the same action system;
**GestureDetector** classifies taps/long-presses/swipes/pinches. On Android the
pad is enabled automatically (and mouse-emulated on desktop for testing).

## 6. Scene & components

`Scene` owns entities, a `PhysicsWorld` and a `ParticleSystem`. Entities are
lightweight bags of components:

- `Transform` — position/rotation/scale + interpolation snapshots
- `SpriteComponent` — z-sorted drawing from the interpolated transform
- `AnimatorComponent` — plays `Animation`s onto the sprite
- `PhysicsComponent` — Box2D body; syncs body ↔ transform each fixed step
- `ParticleEmitterComponent` — continuous emitters or bursts
- `Behavior` — your game logic (`onUpdate`, `onCollision`, `onRender`)

Fixed update order (documented, deterministic):

1. snapshot transforms (`prev ← current`)
2. non-behavior components (animators, emitters)
3. behaviors (game logic)
4. `PhysicsWorld::step(FIXED_DT)`
5. physics → transform sync
6. particle simulation

Contacts are dispatched to both entities' components as
`onCollision(const ContactInfo&, bool began)`, with `userData` already resolved
to `Entity*`. Entity destruction is deferred to after the physics step, as
Box2D requires.

## 7. Graphics systems

- **Camera** — `sf::View` wrapper: exponential follow, zoom, bounds clamping,
  trauma-based shake (offset + rotation, decayed), world↔screen conversion.
- **TileMap** — JSON layers:
  - *tile layers*: `"rows"` char-maps with a `"legend"` (readable level files!)
    or numeric `"data"`; `"parallax"` 0..1 (0 = screen-locked, 1 = world-locked);
    `"collision": true` generates static Box2D bodies with merged horizontal runs.
  - *object layers*: typed objects with free-form props → spawn points,
    enemies, triggers (`objectsOfType("coin")`).
- **ParticleSystem** — fixed pool; configs describe spawn cone, lifetime,
  gravity/drag, size and color curves; drawn grouped by texture/blend mode.
- **Transition** — fade/slide with easing and a `midpoint` callback — the safe
  moment to swap scenes; plus full-screen flashes.
- **DebugDraw** — complete `b2Draw` implementation with translucency, wired to
  `PhysicsWorld::drawDebug()` (F3 in the demo).

## 8. UI

Flat widget list (no retained tree overhead): `Label`, `Button`, `Toggle`,
`Slider`, `ProgressBar`, `Panel`, and `Menu` with keyboard/gamepad/touch
navigation. Widgets draw in the screen-space `guiView`; a `Theme` controls
fonts/colors/spacing. Pointer events are normalized by
`pointerFromEvent()` (mouse + touch).

## 9. Level format (demo)

`resource/levels/level1.json` is generated by `tools/make_level.py`:

```json
{
  "tile_size": 32,
  "tileset": { "texture": "art/tiles", "columns": 4, "tile_count": 4 },
  "layers": [
    { "name": "background", "type": "tile", "parallax": 0.35,
      "legend": { "X": 3 }, "rows": ["....XX....", "..."] },
    { "name": "solids", "type": "tile", "collision": true,
      "legend": { "#": 1, "%": 2, "X": 3, "=": 4 }, "rows": ["..."] },
    { "name": "entities", "type": "object",
      "objects": [ { "type": "player", "x": 64, "y": 400 },
                   { "type": "enemy", "x": 480, "y": 416,
                     "props": { "patrol": 130, "speed": 75 } } ] }
  ]
}
```

Legend values map chars to tileset indices (1-based). Objects become game
entities in `game/src/Level.cpp`.

## 10. Android considerations

- Same sources, same assets, same config (`android/app/build.gradle` syncs
  `config.json` + `resource/` into APK assets; `sf::FileInputStream` reads them
  transparently).
- SFML's `NativeActivity` + `libsfml-activity.so` bootstrap loads
  `libboil2d-game.so` and calls your `main()` — see `android/app/src/main/`.
- `Engine` pauses the loop on focus loss (`pause_on_focus_loss`), so the app
  suspends cleanly when backgrounded; `platform::vibrate()` exposes device
  feedback.

## 11. Where the starter's roadmap landed

| boil2d starter note | status |
|---|---|
| Menu class with navigation & theming | `boil2d::ui::Menu` + widgets |
| Generic movement helpers | `Math` (approach/easing) + `PlayerBehavior` |
| App class with `run()` and shared services | `boil2d::Engine` + `Context` |
| Level/Gameplay state layer | `Scene` + tile maps + demo `PlayState` |
| Complete debug draw with transparency & toggles | `boil2d::DebugDraw` (all `b2Draw` methods) |
| Resource loading in the app | `boil2d::Resources` (typed cache, Android-safe) |
| Fixed timestep w/ interpolation | `Engine::run` + `Transform` snapshots |
| Config parsing | `boil2d::Config` (jsoncpp) |
