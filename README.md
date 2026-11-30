# rts-pathfinding
This repository implements path finding algorithms for real-time strategy games that use a RiskyLab Tilemap Editor map.

## Build and Run

Prerequisites: CMake 3.20 or newer, Ninja, and a C++17 compiler. The first configure downloads GoogleTest, so it needs network access.

All commands are run from the repository root.

### Configure, Build, Run, and Test

```sh
cmake -S . -B build -G Ninja
cmake --build build
./build/pathfind
ctest --test-dir build --output-on-failure
```
