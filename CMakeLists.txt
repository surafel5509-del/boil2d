cmake_minimum_required(VERSION 3.16)
project(boil2d VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

# ---------------------------------------------------------------- third-party
# jsoncpp (vendored in lib/jsoncpp — from the original boil2d starter)
add_library(jsoncpp STATIC lib/jsoncpp/jsoncpp.cpp)
target_include_directories(jsoncpp PUBLIC lib/jsoncpp)

# Box2D 2.4 — system package, vendored deps/box2d, or fetched
find_package(box2d QUIET)
if(box2d_FOUND)
    message(STATUS "Using system Box2D")
    set(BOX2D_TARGET box2d::box2d)
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/deps/box2d/src")
    message(STATUS "Using deps/box2D sources")
    file(GLOB BOX2D_SRC deps/box2d/src/*.cpp deps/box2d/src/*/*.cpp)
    add_library(box2d STATIC ${BOX2D_SRC})
    target_include_directories(box2d PUBLIC deps/box2d/include)
    set(BOX2D_TARGET box2d)
else()
    message(STATUS "Fetching Box2D 2.4.1")
    include(FetchContent)
    FetchContent_Declare(box2d
        GIT_REPOSITORY https://github.com/erincatto/box2d.git
        GIT_TAG v2.4.1)
    set(BOX2D_BUILD_UNIT_TESTS OFF CACHE BOOL "" FORCE)
    set(BOX2D_BUILD_TESTBED OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(box2d)
    set(BOX2D_TARGET box2d)
endif()

# ---------------------------------------------------------------- engine
# SFML 2.5/2.6
find_package(SFML 2.5 COMPONENTS system window graphics audio REQUIRED)

file(GLOB ENGINE_SRC
    engine/src/*.cpp
    engine/src/*/*.cpp)
add_library(boil2d-engine STATIC ${ENGINE_SRC})
target_include_directories(boil2d-engine PUBLIC engine/include)
target_link_libraries(boil2d-engine PUBLIC jsoncpp ${BOX2D_TARGET} sfml-system sfml-window sfml-graphics sfml-audio)

# ---------------------------------------------------------------- demo game
file(GLOB GAME_SRC game/src/*.cpp)
add_executable(neonhop ${GAME_SRC})
target_include_directories(neonhop PRIVATE game/include)
target_link_libraries(neonhop PRIVATE boil2d-engine)

# ---------------------------------------------------------------- tests
# Headless engine-core tests: link against SFML stubs (tests/sfml_stubs.cpp)
# instead of real SFML, so they run on CI without a GPU or window system.
enable_testing()
add_executable(smoke_tests
    tests/smoke_tests.cpp
    tests/sfml_stubs.cpp
    engine/src/core/Config.cpp
    engine/src/core/File.cpp
    engine/src/core/Logger.cpp
    engine/src/core/StateStack.cpp
    engine/src/graphics/Animation.cpp
    engine/src/graphics/Particles.cpp
    engine/src/graphics/DebugDraw.cpp
    engine/src/physics/Physics.cpp)
target_include_directories(smoke_tests PRIVATE engine/include)
target_link_libraries(smoke_tests PRIVATE jsoncpp ${BOX2D_TARGET})
add_test(NAME core COMMAND smoke_tests)

# ---------------------------------------------------------------- install
install(TARGETS neonhop RUNTIME DESTINATION bin)
install(DIRECTORY resource/ DESTINATION share/boil2d/resource)
