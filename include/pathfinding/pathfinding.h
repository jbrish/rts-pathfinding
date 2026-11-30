#pragma once

#include <memory>
#include <vector>

#include "pathfinding/map.h"
#include "pathfinding/math_utils.h"

namespace pathfinding {

// Finds the shortest path for a single unit from start to target using A* with the
// Manhattan distance heuristic. Units move one tile at a time (up, down, left, right),
// each move costs 1, and they can't enter Elevated tiles or leave the grid.
// Returns the full path including start and target, or nullptr if no path exists
// (including when start or target is off the grid or on an Elevated tile).
std::unique_ptr<std::vector<Position>> findPath(const Grid& grid, Position start, Position target);

}  // namespace pathfinding
