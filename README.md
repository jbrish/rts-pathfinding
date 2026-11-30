# rts-pathfinding

## Overview

A C++17 single-unit pathfinder for real-time strategy maps made with the RiskyLab Tilemap Editor. `pathfind` loads a map JSON file, checks it, and builds a tile grid from its `world` layer. It then runs A* with a Manhattan distance heuristic from the start tile to each target tile. Units move one tile at a time (up, down, left, right), each move costs 1, and they can't enter elevated tiles. The program prints the path and a text map to the terminal, and writes an SVG drawing and a JSON list of moves to `data/results/`.

## Build and Run

Prerequisites: CMake 3.20 or newer, Ninja, and a C++17 compiler. The first configure downloads GoogleTest and nlohmann/json, so it needs network access. Run all commands from the repository root.

```sh
cmake -S . -B build -G Ninja
cmake --build build
./build/pathfind data/maps/default_map.json ground
ctest --test-dir build --output-on-failure
```

Usage: `./build/pathfind [map.json] [fail|ground|elevated]`

- `map.json`: the map file to load. Default: `data/maps/default_map.json`.
- `fail|ground|elevated`: what to do with tile values that aren't Ground (-1), Elevated (3), Start (8.1) or Target (0.5). `fail` (the default) stops with an error. `ground` and `elevated` treat the tile as that type.

Exit codes: `0` success, `1` map load error or results not written, `2` bad arguments.

## Sample Output

`./build/pathfind data/maps/default_map.json ground`

```
Loaded data/maps/default_map.json
  size:    32 x 32 tiles
  start:   (25, 0)
  targets: (8, 30)
  layer:   world
  tileset: MapEditor Tileset_woodland.png (512 x 512)
  canvas:  1024 x 1024

Path from (0, 25) to (30, 8) [x, y]: 95 moves
  (0, 25) -> (1, 25) -> (2, 25) -> ... -> (29, 8) -> (30, 8)
----------------------------------
|   X       X    X          X X  |
...
|SOOX X   XX OOOX      XX XXXXX  |
...
----------------------------------

Saved data/results/default_map.svg and data/results/default_map.json
```

The text map uses a blank space for ground, `X` for elevated, `S` for the start, `T` for a target and `O` for the path.

`data/results/default_map.svg`:

![Shortest path on default_map](data/results/default_map.svg)

`data/results/default_map.json` stores the start, target, move count, path positions and step directions for each target.

## Project Structure

| File | Description |
|---|---|
| `CMakeLists.txt` | Top-level build: C++17 settings, the nlohmann/json download, the libraries and the `pathfind` program. |
| `include/pathfinding/math_utils.h` | `Position` (x, y) type, `add` and `manhattanDistance`. |
| `include/pathfinding/map.h` | `TileType`, `InvalidTilePolicy`, `GridIndex`, `MapMetadata`, `MapLoadError`, the `Grid` class, `loadMap` and `parseMap`. |
| `include/pathfinding/pathfinding.h` | `findPath`: single-unit A* search. |
| `include/pathfinding/visualization.h` | `PathResult` and the text, SVG and JSON output functions. |
| `src/main.cpp` | Command-line program: loads a map, finds a path to each target, prints them and saves the results. |
| `src/math_utils.cpp` | Code for the integer sum and Manhattan distance. |
| `src/map.cpp` | Reads the map JSON, checks it, maps tile values per tileset and builds the `Grid`. |
| `src/pathfinding.cpp` | A* search over the `Grid` with a Manhattan distance heuristic. |
| `src/visualization.cpp` | Text map printer, SVG writer and movement JSON writer. |
| `tests/CMakeLists.txt` | GoogleTest download and the test programs. |
| `tests/math_utils_test.cpp` | Tests for `add`. |
| `tests/map_test.cpp` | Tests for `tileTypeFromValue` and `parseMap`. |
| `tests/pathfinding_test.cpp` | Tests for `findPath`: an enclosed target and an open grid. |
| `data/maps/default_map.json` | Sample 32 x 32 RiskyLab Tilemap Editor map. |
| `data/results/default_map.svg` | SVG of the path found on `default_map.json`. |
| `data/results/default_map.json` | Move list for the path found on `default_map.json`. |
| `claude_summary.md` | Log of the Claude Code session that built this project. |
| `LICENSE` | MIT License. |

## Design Decisions

**Build**
- CMake with Ninja and C++17. Each part of the code is its own library (`math_utils`, `pathfinding_map`, `pathfinding`, `visualization`), so tests link only what they need.
- Third-party libraries are downloaded by CMake when you configure, so nothing needs to be installed beforehand.

**Map parsing**
- Only the layer named `world` is read. Any other layer prints `Ignoring layer '<name>'`. A map with no `world` layer is an error.
- Tile sizes come from the `tilesets` entry whose `name` matches the `world` layer's `tileset` field.
- The grid has `tilewidth` columns and `tileheight` rows. `canvas` is stored as metadata but not used for sizing. The layer data must have exactly `tilewidth * tileheight` values, read row by row.
- Tile values depend on the tileset. Only `MapEditor Tileset_woodland.png` is supported: Ground -1, Elevated 3, Start 8.1, Target 0.5. A C++ enum can't hold fractional values, so `TileType` is a plain enum and the numbers live in a lookup table. Values match within 1e-6.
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

**Coordinates**
- `Position` is `(x, y)`, with x the column and y the row. It's used for paths and the Manhattan distance.
- `GridIndex` is `(row, col)` and is used inside `Grid`. The terminal summary prints `(row, col)` and the path prints `(x, y)`.

**Output**
- The text printer, SVG writer and JSON writer are in `visualization.cpp`, separate from the A* code.
- Results go to `data/results/<map file name>.svg` and `.json`, relative to the folder the program runs from.
- SVG: white ground tiles with a light-gray outline, green elevated tiles and a black boundary. The start is a blue circle, the target a blue X and the path a blue dashed line.
- JSON: for each target, `start`, `target`, `moves`, `path` (a list of `{x, y}`) and `directions` (`up`, `down`, `left` or `right`). An unreachable target has `null` for `moves`, `path` and `directions`.

## Third-Party Libraries

| Library | Version | Description |
|---|---|---|
| [nlohmann/json](https://github.com/nlohmann/json) | 3.11.3 | Header-only JSON library, used to read map files and write the results JSON. |
| [GoogleTest](https://github.com/google/googletest) | 1.15.2 | Google's C++ testing framework, used for the unit tests run by `ctest`. |

## Development

This project was built with help from Claude Code. The session log, with prompts, planning decisions and responses, is in [claude_summary.md](claude_summary.md).
