#!/usr/bin/env bash
# ============================================================
#  boil2d build driver
#
#  ./build.sh check   compile every engine/game translation unit
#  ./build.sh test    build + run the headless engine-core tests
#  ./build.sh game    build the desktop demo game (needs SFML)
#  ./build.sh all     check + test + game
#
#  Missing third-party headers (SFML, Box2D) are fetched into
#  ./deps automatically (compile-check targets only).
# ============================================================
set -euo pipefail
cd "$(dirname "$0")"

SFML_VERSION="2.6.1"
BOX2D_VERSION="2.4.1"
CXX="${CXX:-g++}"
CXXFLAGS="-std=c++17 -Wall -Wextra -O2"
INCLUDES="-Iengine/include -Igame/include -Ilib/jsoncpp"
BUILD_DIR="build"

# ---------------------------------------------------------- deps
fetch_deps() {
    mkdir -p deps
    if [ ! -d deps/sfml/include ]; then
        echo ">> fetching SFML ${SFML_VERSION} headers..."
        curl -sL -o /tmp/sfml.tar.gz \
            "https://codeload.github.com/SFML/SFML/tar.gz/refs/tags/${SFML_VERSION}"
        tar xzf /tmp/sfml.tar.gz -C deps
        mv "deps/SFML-${SFML_VERSION}" deps/sfml
    fi
    if [ ! -d deps/box2d/include ]; then
        echo ">> fetching Box2D ${BOX2D_VERSION}..."
        curl -sL -o /tmp/box2d.tar.gz \
            "https://codeload.github.com/erincatto/box2d/tar.gz/refs/tags/v${BOX2D_VERSION}"
        tar xzf /tmp/box2d.tar.gz -C deps
        mv "deps/box2d-${BOX2D_VERSION}" deps/box2d
    fi
}

# ---------------------------------------------------------- check
do_check() {
    fetch_deps
    INCLUDES="$INCLUDES -Ideps/sfml/include -Ideps/box2d/include"
    mkdir -p "$BUILD_DIR/obj"
    local fail=0
    for f in $(find engine/src game/src tests -name '*.cpp'); do
        local out="$BUILD_DIR/obj/$(basename "${f%.cpp}").o"
        echo "   CXX $f"
        if ! $CXX $CXXFLAGS -c "$f" -o "$out" $INCLUDES; then
            fail=1
        fi
    done
    [ "$fail" -eq 0 ] && echo ">> compile check OK" || { echo ">> compile check FAILED"; exit 1; }
}

# ---------------------------------------------------------- tests
build_deps_objects() {
    mkdir -p "$BUILD_DIR/deps"
    if [ ! -f "$BUILD_DIR/deps/jsoncpp.o" ]; then
        $CXX $CXXFLAGS -c lib/jsoncpp/jsoncpp.cpp -o "$BUILD_DIR/deps/jsoncpp.o" -Ilib/jsoncpp
    fi
    if [ ! -f "$BUILD_DIR/deps/b2_world.o" ]; then
        ( cd deps/box2d/src
          for f in $(find . -name '*.cpp'); do
              $CXX $CXXFLAGS -c "$f" \
                  -o "../../../$BUILD_DIR/deps/b2_$(basename "${f%.cpp}").o" \
                  -I../include -I.
          done )
    fi
}

do_test() {
    fetch_deps
    build_deps_objects
    mkdir -p "$BUILD_DIR/obj"
    local INC="$INCLUDES -Ideps/sfml/include -Ideps/box2d/include"
    local CORE_SRC="
        engine/src/core/Config.cpp engine/src/core/File.cpp
        engine/src/core/Logger.cpp engine/src/core/StateStack.cpp
        engine/src/graphics/Animation.cpp engine/src/graphics/Particles.cpp
        engine/src/graphics/DebugDraw.cpp engine/src/physics/Physics.cpp"

    for f in $CORE_SRC tests/smoke_tests.cpp tests/sfml_stubs.cpp; do
        $CXX $CXXFLAGS -c "$f" -o "$BUILD_DIR/obj/$(basename "${f%.cpp}").o" $INC
    done

    $CXX $CXXFLAGS -o "$BUILD_DIR/smoke_tests" \
        "$BUILD_DIR/obj/smoke_tests.o" "$BUILD_DIR/obj/sfml_stubs.o" \
        "$BUILD_DIR/obj/Config.o" "$BUILD_DIR/obj/File.o" \
        "$BUILD_DIR/obj/Logger.o" "$BUILD_DIR/obj/StateStack.o" \
        "$BUILD_DIR/obj/Animation.o" "$BUILD_DIR/obj/Particles.o" \
        "$BUILD_DIR/obj/DebugDraw.o" "$BUILD_DIR/obj/Physics.o" \
        "$BUILD_DIR/deps/jsoncpp.o" "$BUILD_DIR"/deps/b2_*.o \
        -lpthread

    echo ">> running engine core tests..."
    "$BUILD_DIR/smoke_tests"
}

# ---------------------------------------------------------- game (desktop)
do_game() {
    if ! pkg-config --exists sfml-graphics 2>/dev/null && \
       [ ! -d /usr/include/SFML ] && [ ! -d /usr/local/include/SFML ]; then
        echo ">> SFML not found on this system."
        echo ">> Install SFML 2.6 + Box2D 2.4 (e.g. 'apt install libsfml-dev libbox2d-dev')"
        echo ">> or use CMake:  cmake -B build && cmake --build build"
        exit 1
    fi
    mkdir -p bin
    echo ">> building NEON HOP (desktop)..."
    # shellcheck disable=SC2046
    $CXX $CXXFLAGS -o bin/neonhop \
        lib/jsoncpp/jsoncpp.cpp \
        $(find engine/src game/src -name '*.cpp') \
        $INCLUDES \
        -lsfml-graphics -lsfml-window -lsfml-system -lsfml-audio -lBox2D
    echo ">> built bin/neonhop — run it with ./go.sh"
}

# ---------------------------------------------------------- dispatch
case "${1:-all}" in
    check) do_check ;;
    test)  do_test ;;
    game)  do_game ;;
    all)   do_check; do_test; do_game || true ;;
    *)     echo "usage: $0 [check|test|game|all]"; exit 1 ;;
esac
