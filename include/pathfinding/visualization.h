#pragma once

#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "pathfinding/map.h"
#include "pathfinding/math_utils.h"

namespace pathfinding {

// One pathfinding query and its result. path is nullptr when no path exists.
struct PathResult {
    Position start;
    Position target;
    std::unique_ptr<std::vector<Position>> path;
};

// Prints the grid with a path drawn on it, surrounded by a '-' / '|' border:
//   ' ' ground, 'X' elevated, 'S' start, 'T' target, 'O' path.
// Start and target tiles keep their letters. Pass nullptr for path to print the grid alone.
void printPath(std::ostream& out, const Grid& grid, const std::vector<Position>* path);

// Writes an SVG of the grid: white ground tiles, green elevated tiles, a black boundary,
// and for each result a blue circle at the start, a blue X at the target, and a blue
// dashed line along the path (when one was found).
void writeSvg(std::ostream& out, const Grid& grid, const std::vector<PathResult>& results);

// Writes the results as JSON: for each, the start, target, move count, path positions,
// and step directions ("up", "down", "left", "right"). Unreachable targets get nulls.
void writePathsJson(std::ostream& out, const std::string& mapName, const std::vector<PathResult>& results);

}  // namespace pathfinding
