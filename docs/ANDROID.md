# Building boil2d games for Android

The `android/` directory is a complete Gradle + NDK project that builds the
same engine, game code and assets as desktop into a native APK using SFML's
`NativeActivity` bootstrap.

**CI:** the repo ships a GitHub Actions workflow
([`.github/workflows/android.yml`](../.github/workflows/android.yml)) that
builds the APK on every push/PR — see [section 8](#8-ci-github-actions).

```
android/
├── build.gradle / settings.gradle / gradle.properties
└── app/
    ├── build.gradle                 (AGP 8, ndk-build, asset sync task)
    └── src/main/
        ├── AndroidManifest.xml      (NativeActivity + sfml-activity loader)
        ├── jni/Android.mk           (engine + game + box2d → libboil2d-game.so)
        ├── jni/Application.mk       (ABIs, STL, platform)
        └── res/                     (strings, theme, launcher icon)
```

## 1. Prerequisites

| Tool | Version |
|---|---|
| Android SDK | compileSdk 34 (via Android Studio or `sdkmanager`) |
| Android NDK | r25 or newer (`$NDK` or `ndk.dir` set) |
| CMake | 3.10+ (to build SFML) |
| JDK | 17 (for AGP 8) |
| Gradle | 8.x (`gradle wrapper --gradle-version 8.4` once, or Android Studio) |
| SFML sources | 2.6.x — fetched by `./build.sh check`, or download from GitHub |
| Box2D sources | 2.4.x in `deps/box2d` (any `./build.sh` invocation fetches them) |

Make sure the repo contains `deps/box2d` (run `./build.sh check` once from the
repo root).

## 2. Build the SFML Android SDK (once)

SFML is compiled with the NDK toolchain and installed into the NDK's module
search path so `$(call import-module,third_party/sfml)` finds it:

```bash
# from the repo root (deps/sfml holds the SFML 2.6.1 sources)
cmake -S deps/sfml -B build-sfml-android \
  -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-21 \
  -DCMAKE_BUILD_TYPE=Release \
  -DSFML_BUILD_AUDIO=ON

cmake --build build-sfml-android -j
cmake --install build-sfml-android     # installs to $NDK/sources/third_party/sfml
```

Repeat for every ABI you target (`armeabi-v7a`, `x86_64` for the emulator) —
`make install` accumulates `lib/<abi>/` folders next to a single `Android.mk`.

Resulting layout (created by SFML's install rules):

```
$NDK/sources/third_party/sfml/
├── Android.mk            # prebuilt module definitions
├── include/SFML/...
├── lib/<abi>/libsfml-{system,window,graphics,audio,main,activity}.so/.a
└── extlibs/...           # openal, freetype
```

> Debug builds of SFML produce `*-d` module names
> (`sfml-system-d`, `sfml-activity-d` …). If you link a debug SFML, change the
> `LOCAL_SHARED_LIBRARIES` names in `android/app/src/main/jni/Android.mk`
> accordingly (and `android.app.lib_name` in the manifest to `sfml-activity-d`).

## 3. Build the game APK

```bash
cd android
gradle wrapper --gradle-version 8.4   # once, if you don't have Gradle installed
./gradlew assembleDebug               # → app/build/outputs/apk/debug/app-debug.apk
```

Or open the `android/` folder in Android Studio and press **Run**.

Release build (`assembleRelease`) requires your own signing config — add a
`signingConfigs` block to `android/app/build.gradle` as for any Android app.

## 4. How the pieces connect

1. **Manifest** launches `android.app.NativeActivity` with
   `android.app.lib_name = sfml-activity` — SFML's activity bootstrap.
2. `libsfml-activity.so` reads `sfml.app.lib_name = boil2d-game`, loads
   `libboil2d-game.so` (built by `app/src/main/jni/Android.mk`), wires up the
   SFML modules and calls your `main()` — the exact same `game/src/main.cpp`
   as desktop.
3. **Assets**: the `syncAssets` Gradle task copies `config.json` and
   `resource/` into the APK assets tree before every build. On Android
   `sf::FileInputStream` reads APK assets transparently, so every
   `loadFromFile("resource/...")` in the engine works unchanged.
4. **Lifecycle**: backgrounding the app delivers `LostFocus`; `Engine` pauses
   the fixed-step loop and audio (`pause_on_focus_loss: true` by default on
   Android) and resumes on focus.

## 5. Input & UX on mobile

- The **virtual gamepad** (config-driven: `input/virtual_pad`) is enabled
  automatically on Android — floating stick on the left 42% of the screen,
  action buttons on the right.
- `GestureDetector` provides tap/swipe/pinch for menus; all UI widgets accept
  touch through the same pointer events as the mouse.
- The activity runs fullscreen landscape (`sensorLandscape`) and keeps the
  screen on (`platform::keepScreenOn()`, applied by the engine at startup via
  `FLAG_KEEP_SCREEN_ON`; the fullscreen theme lives in `res/values/styles.xml`).
- `boil2d::platform::vibrate(ms)` triggers the device vibrator (permission is
  declared in the manifest).

## 6. Emulator notes

- Build the `x86_64` ABI (already in `Application.mk`) for the standard
  emulator images.
- The emulator's GLES is fine for SFML 2.6; use API 21+ system images.
- Audio works on emulator but timing can differ — the fixed-timestep loop
  absorbs it.

## 7. Troubleshooting

| Symptom | Fix |
|---|---|
| `import-module,third_party/sfml` fails | SFML SDK not installed into `$NDK/sources/third_party/sfml` (step 2) |
| `UnsatisfiedLinkError` / activity crashes instantly | `sfml.app.lib_name` must match your `LOCAL_MODULE` (`boil2d-game`); check `adb logcat` |
| Black screen, no assets | check the `syncAssets` output under `app/build/generated/assets/main/` |
| Linker errors about `sfml-*-d` | you built release SFML but link debug names (or vice versa) — see the note in step 2 |
| ARMv7 native libs missing on old devices | add `armeabi-v7a` to `ndk.abiFilters` and rebuild SFML for that ABI |

## 8. CI (GitHub Actions)

`.github/workflows/android.yml` builds the APK automatically:

| Job | What it does |
|---|---|
| `engine-tests` | runs the headless engine-core test suite (`./build.sh test`) |
| `build-apk` | installs the pinned NDK + SDK, builds **SFML for Android** (armeabi-v7a / arm64-v8a / x86_64, cached between runs), fetches Box2D, and runs `gradle assembleDebug` in `android/` |

The workflow triggers on pushes to `master`, `main`, `arena/**`, on pull
requests, and manually (`workflow_dispatch`). The finished APK is uploaded as
the **`neon-hop-debug-apk`** artifact on every run (30-day retention) —
download it from the run's *Artifacts* section and install with
`adb install app-debug.apk`.

Notes:

- The NDK version is pinned once in `android/app/build.gradle`
  (`ndkVersion "26.1.10909125"`) and mirrored in the workflow — change both
  together.
- The SFML Android SDK install tree
  (`$NDK/sources/third_party/sfml`) is cached with key
  `sfml-<version>-ndk-<version>-abi-v1`; bump the `-v1` suffix if you change
  build flags.
- To ship a signed release APK, add a `signingConfigs` block to
  `android/app/build.gradle`, run `gradle assembleRelease`, and store the
  keystore + passwords as encrypted repository secrets.
