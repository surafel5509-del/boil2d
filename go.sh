#!/usr/bin/env bash
# Quick dev loop: build and run the demo game.
# (Predecessor of this script compiled the old boil2d starter.)
set -e
cd "$(dirname "$0")"
./build.sh game
./bin/neonhop "$@"
