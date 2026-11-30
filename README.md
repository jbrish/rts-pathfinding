# rts-pathfinding

## Overview

A C++17 multi-unit pathfinder for real-time strategy maps made with the RiskyLab Tilemap Editor. `pathfind` loads a map JSON file, checks it, and builds a tile grid from its `world` layer. M units spawn one per time step on the start tile, and each is paired with one of N numbered targets, either in turn or at random. They are planned in spawn order with space-time A* using a Manhattan distance heuristic. Each time step a unit moves one tile up, down, left or right, or waits. Units can't enter elevated tiles, share a tile at the same time step, or swap tiles, and each one leaves the grid when it reaches its target. The program prints each unit's timed path and a text map, and writes an animated SVG, a static SVG and a JSON list of moves to `data/results/`.

## Build and Run

Prerequisites: CMake 3.20 or newer, Ninja, and a C++17 compiler. The first configure downloads GoogleTest and nlohmann/json, so it needs network access. [Doxygen](https://www.doxygen.nl) is optional and only needed for the API documentation. Run all commands from the repository root.

```sh
cmake -S . -B build -G Ninja
cmake --build build
./build/pathfind data/maps/default_map.json ground
./build/pathfind data/maps/default_map_multi_target.json ground 7 random
ctest --test-dir build --output-on-failure
```

Usage: `./build/pathfind [map.json] [fail|ground|elevated] [units] [roundrobin|random] [seed]`

- `map.json`: the map file to load. Default: `data/maps/default_map.json`.
- `fail|ground|elevated`: what to do with tile values that aren't Ground (-1), Elevated (3), Start (8.1) or a Target (0.50–0.59). `fail` (the default) stops with an error. `ground` and `elevated` treat the tile as that type.
- `units`: how many units to route, M. Default: the number of targets. It must satisfy N ≤ M ≤ the number of walkable tiles, where N counts only targets reachable from the start.
- `roundrobin|random`: how units are paired with targets. Default: `roundrobin`.
- `seed`: the seed for `random` pairing. Default: `0`.

Exit codes: `0` success (including when no plan is found), `1` map load error or results not written, `2` bad arguments or unit count out of range.

### API Documentation

The headers and sources use Doxygen comments. If Doxygen was installed when CMake configured, the `docs` target writes HTML to `build/docs/html/`, with this README as the main page:

```sh
cmake --build build --target docs
open build/docs/html/index.html
```

`open` is the macOS command; use `xdg-open` on Linux. If Doxygen is installed after the first configure, run `cmake -S . -B build -G Ninja` again so the `docs` target is created.

## Sample Output

### Single target, default settings

`./build/pathfind data/maps/default_map.json ground`

```
Loaded data/maps/default_map.json
  size:     32 x 32 tiles (673 walkable)
  start:    (0, 25) [x, y]
  targets:  0 at (30, 8)
  units:    1, round-robin assignment
  layer:    world
  tileset:  MapEditor Tileset_woodland.png (512 x 512)
  canvas:   1024 x 1024

Unit 0 -> target 0 (30, 8): spawn t=0, arrive t=95, 95 steps (0 waits)
  (0, 25) -> (1, 25) -> (2, 25) -> ... -> (29, 8) -> (30, 8)

----------------------------------
|   X       X    X          X X  |
...
|SOOX X   XX OOOX      XX XXXXX  |
...
----------------------------------

Saved data/results/default_map.svg, data/results/default_map_static.svg and data/results/default_map.json
```

The text map uses a blank space for ground, `X` for elevated, `S` for the start, `T` for a target and `O` for any unit's path.

`data/results/default_map_static.svg`:

![Single-unit path on default_map](data/results/default_map_static.svg)

### Multiple targets, 7 units with random pairing

`./build/pathfind data/maps/default_map_multi_target.json ground 7 random`

```
  targets:  0 at (30, 8), 1 at (12, 1), 2 at (6, 22), 3 at (31, 30), 4 at (13, 25)
  units:    7, random assignment (seed 0)
warning: target 1 at (12, 1) can't be reached from the start; skipping it

Unit 0 -> target 0 (30, 8): spawn t=0, arrive t=95, 95 steps (0 waits)
Unit 1 -> target 2 (6, 22): spawn t=1, arrive t=18, 17 steps (0 waits)
Unit 2 -> target 4 (13, 25): spawn t=2, arrive t=41, 39 steps (0 waits)
Unit 3 -> target 4 (13, 25): spawn t=3, arrive t=42, 39 steps (0 waits)
Unit 4 -> target 0 (30, 8): spawn t=4, arrive t=99, 95 steps (0 waits)
Unit 5 -> target 2 (6, 22): spawn t=5, arrive t=22, 17 steps (0 waits)
Unit 6 -> target 3 (31, 30): spawn t=6, arrive t=50, 44 steps (0 waits)
```

(Lines trimmed: the map details, each unit's position list and the text map are omitted.)

`data/results/default_map_multi_target.svg` plays at 8 time steps per second and loops. Each unit is a numbered orange circle:

![Seven units routed on default_map_multi_target](data/results/default_map_multi_target.svg)

Each run's JSON file (for example `data/results/default_map_multi_target.json`) stores, for each unit, its target id, spawn and arrival times, step and wait counts, its position at each time step, and its step directions.

## Project Structure

| File | Description |
|---|---|
| `CMakeLists.txt` | Top-level build: C++17 settings, the nlohmann/json download, the libraries and the `pathfind` program. |
| `include/pathfinding/math_utils.h` | `Position` (x, y) type, `add` and `manhattanDistance`. |
| `include/pathfinding/map.h` | `TileType`, `InvalidTilePolicy`, `GridIndex`, `MapMetadata`, `MapLoadError`, the `Grid` class, `loadMap` and `parseMap`. |
| `include/pathfinding/pathfinding.h` | `findPath` (single-unit A*), `UnitPlan`, `countWalkableTiles`, `TargetAssignment` and `planUnits` (multi-unit space-time A*). |
| `include/pathfinding/visualization.h` | Text map, SVG (animated or static) and JSON output functions for a multi-unit plan. |
| `src/main.cpp` | Command-line program: loads a map, plans M units, prints their paths and saves the results. |
| `src/math_utils.cpp` | Code for the integer sum and Manhattan distance. |
| `src/map.cpp` | Reads the map JSON, checks it, maps tile values and target ids per tileset, and builds the `Grid`. |
| `src/pathfinding.cpp` | Single-unit A* and prioritized space-time A* for multiple units, both with a Manhattan heuristic. |
| `src/visualization.cpp` | Text map printer, SVG writer and movement JSON writer. |
| `tests/CMakeLists.txt` | GoogleTest download and the test programs. |
| `tests/math_utils_test.cpp` | Tests for `add`. |
| `tests/map_test.cpp` | Tests for `tileTypeFromValue` and `parseMap`. |
| `tests/pathfinding_test.cpp` | Tests for `findPath`: an enclosed target and an open grid. |
| `data/maps/default_map.json` | Sample 32 x 32 RiskyLab Tilemap Editor map with one target. |
| `data/maps/default_map_multi_target.json` | The same map with five targets, 0.50–0.54. 0.51 can't be reached from the start. |
| `data/results/default_map.svg` | Animated SVG of the single-unit plan on `default_map.json`. |
| `data/results/default_map_static.svg` | Static SVG of the single-unit plan on `default_map.json`. |
| `data/results/default_map.json` | Move list for the single-unit plan on `default_map.json`. |
| `data/results/default_map_multi_target.svg` | Animated SVG of the 7-unit random plan on `default_map_multi_target.json`. |
| `data/results/default_map_multi_target_static.svg` | Static SVG of the 7-unit random plan on `default_map_multi_target.json`. |
| `data/results/default_map_multi_target.json` | Move list for the 7-unit random plan on `default_map_multi_target.json`. |
| `claude_summary.md` | Log of the Claude Code session that built this project. |
| `LICENSE` | MIT License. |

## Design Decisions

**Build**
- CMake with Ninja and C++17. Each part of the code is its own library (`math_utils`, `pathfinding_map`, `pathfinding`, `visualization`), so tests link only what they need.
- Third-party libraries are downloaded by CMake when you configure, so nothing needs to be installed beforehand.
- API documentation uses Doxygen comments (`/** ... */` blocks with `@brief`, `@param`, `@return` and `@throws`) in every header and source file. The `docs` target is built with CMake's `doxygen_add_docs`, so the Doxygen settings live in `CMakeLists.txt` and there's no separate Doxyfile. It's only created when Doxygen is found, so the normal build never needs Doxygen.

**Map parsing**
- Only the layer named `world` is read. Any other layer prints `Ignoring layer '<name>'`. A map with no `world` layer is an error.
- Tile sizes come from the `tilesets` entry whose `name` matches the `world` layer's `tileset` field.
- The grid has `tilewidth` columns and `tileheight` rows. `canvas` is stored as metadata but not used for sizing. The layer data must have exactly `tilewidth * tileheight` values, read row by row.
- Tile values depend on the tileset. Only `MapEditor Tileset_woodland.png` is supported: Ground -1, Elevated 3, Start 8.1, Target 0.5.
- Targets are numbered by their second decimal digit: 0.50 is target 0, 0.51 is target 1, and so on up to 0.59 (at most 10 targets). Ids must be unique and consecutive from 0.50, so `grid.targetIndices()[i]` is target `i`. A C++ enum can't hold fractional values, so `TileType` is a plain enum and the numbers live in a lookup table. Values match within 1e-6.
- An unsupported tileset is an error, checked before any tile is read. Otherwise the `ground` or `elevated` option could silently convert every tile.
- What happens to unknown tile values is set by `InvalidTilePolicy`: `Fail` (the default), `TreatAsGround` or `TreatAsElevated`. `default_map.json` has one unknown value, `0` at row 6, col 28, so it needs `ground` or `elevated` to load.
- A map must have exactly one start and at least one target.
- Every load or validation failure throws `MapLoadError` with a descriptive message.
- `loadMap(path)` reads the file. `parseMap(json)` does the checking, so it also works on JSON already in memory.

**Pathfinding**
- `findPath(grid, start, target)` takes an explicit start and target. The caller picks the pair, for example `grid.startIndex()` and one of `grid.targetIndices()`.
- It returns a `std::unique_ptr<std::vector<Position>>` holding the full path, including the start and target. It returns `nullptr` if no path exists, or if the start or target is off the grid or on an elevated tile.
- Manhattan distance never overestimates the remaining distance for one-tile, unit-cost moves in four directions, so the first path A* finds to the target is a shortest one.
- Of the tiles with the same total estimated cost, the one closest to the target is tried first. Outdated entries in the search queue are skipped when they come up instead of being removed.

**Multiple units**
- Targets that can't be reached from the start are skipped, with a warning on stderr. N is the number of reachable targets.
- `planUnits(grid, M, assignment, seed)` requires N ≤ M ≤ NT, where NT is the number of walkable (non-elevated) tiles. Otherwise it throws `std::invalid_argument`.
- Unit `k` spawns on the start tile at time `k`.
- Pairing (`TargetAssignment`):
  - `RoundRobin` (the default) gives unit `k` the `(k % N)`-th reachable target.
  - `Random` gives each reachable target one unit, picks random targets for the remaining M − N units, then shuffles the order. Either way every reachable target gets at least one unit.
- Random pairing uses only `std::mt19937`, whose output is fixed by the C++ standard, plus its own shuffle. A given seed therefore gives the same pairing on every platform.
- A unit leaves the grid as soon as it reaches its target, which frees the tile for the next unit.
- Each time step a unit moves one tile or waits; both cost 1. No two units may share a tile at the same time step or swap tiles in one step. The start tile is kept free for every later unit's spawn step.
- Units are planned one at a time in spawn order (prioritized planning). Each runs A* over (tile, time) and avoids the tiles and moves reserved by earlier units. Each unit gets its fastest route given the units before it. The method isn't complete: on crowded maps it can fail even when a joint plan exists.
- The search for each unit stops after `max(last reserved time, M - 1) + NT` time steps. By then the grid is empty, so any reachable target would already have been found.
- `planUnits` returns `nullptr` if no target is reachable or any unit can't be routed.
- With one start, one unit spawning per step and units leaving at their targets, every unit can follow its own shortest path without meeting another unit, so plans have no waits. The conflict checks still apply to every move.

**Coordinates**
- `Position` is `(x, y)`, with x the column and y the row. It's used for paths, the Manhattan distance and all terminal output.
- `GridIndex` is `(row, col)` and is used inside `Grid`.

**Output**
- The text printer, SVG writer and JSON writer are in `visualization.cpp`, separate from the A* code.
- Results go to `data/results/<map file name>.svg` (animated), `<map file name>_static.svg` and `<map file name>.json`, relative to the folder the program runs from.
- Both SVGs: white ground tiles with a light-gray outline, green elevated tiles and a black boundary. The start is a blue circle, each target a blue X and each unit's path a blue dashed line.
- SVG animation: SMIL animation at 8 time steps per second, with one frame per time step plus one empty frame before it loops. Each unit is a numbered orange circle that appears on its spawn step and disappears after its arrival step. A `t = k` label above the grid shows the current step.
- JSON: for each unit, `unit`, `target_id`, `spawn_time`, `arrival_time`, `start`, `target`, `steps`, `waits`, `path` (a list of `{x, y}`, one per time step) and `directions` (`up`, `down`, `left`, `right` or `wait`). `units` is `null` when no plan was found.

## Third-Party Libraries

| Library | Version | Description |
|---|---|---|
| [nlohmann/json](https://github.com/nlohmann/json) | 3.11.3 | Header-only JSON library, used to read map files and write the results JSON. |
| [GoogleTest](https://github.com/google/googletest) | 1.15.2 | Google's C++ testing framework, used for the unit tests run by `ctest`. |

## Development

This project was built with help from Claude Code. The session log, with prompts, planning decisions and responses, is in [claude_summary.md](claude_summary.md).
