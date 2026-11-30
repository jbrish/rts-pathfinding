# rts-pathfinding
This repository implements path finding algorithms for real-time strategy games that use a RiskyLab Tilemap Editor map.

## Build and Run

Prerequisites: CMake 3.20 or newer, Ninja, and a C++17 compiler. The first configure downloads GoogleTest and nlohmann/json, so it needs network access.

All commands are run from the repository root.

`pathfind` usage: `./build/pathfind [map.json] [fail|ground|elevated]`. The map defaults to `data/maps/default_map.json`. The second argument sets how tile values other than Ground (-1), Elevated (3), Start (8.1), and Target (0.5) are handled: `fail` (default) stops with an error; `ground` and `elevated` treat them as that tile type.

### Configure, Build, Run, and Test

```sh
cmake -S . -B build -G Ninja
cmake --build build
./build/pathfind data/maps/default_map.json ground
ctest --test-dir build --output-on-failure
```
