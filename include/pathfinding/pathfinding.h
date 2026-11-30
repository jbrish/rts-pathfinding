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

// The route planned for one unit by planUnits.
struct UnitPlan {
    int unit;                    // 0-based, in spawn order
    int targetId;                // index into grid.targetIndices()
    Position target;
    int spawnTime;               // time step the unit appears on the start tile (== unit)
    std::vector<Position> path;  // path[i] is the position at time spawnTime + i; ends at target
};

// Number of tiles a unit can stand on (every tile that isn't Elevated).
int countWalkableTiles(const Grid& grid);

// How planUnits pairs units with targets.
enum class TargetAssignment {
    RoundRobin,  // unit k gets the (k % N)-th usable target
    Random,      // every usable target gets one unit, the rest get random targets, order shuffled
};

// Plans routes for unitCount units from the grid's start to its targets.
// Targets that can't be reached from the start are skipped (with a warning on stderr); the
// remaining N "usable" targets are paired with units according to `assignment`. Random
// assignment is reproducible for a given seed.
// Unit k spawns on the start tile at time k.
// Each time step a unit moves one tile up, down, left, or right, or waits in place. No two
// units share a tile at the same time step or swap tiles in one step. A unit leaves the
// grid as soon as it reaches its target.
//
// Uses prioritized planning: units are planned in spawn order with space-time A* (Manhattan
// heuristic), each avoiding the tiles and times reserved by earlier units. Each unit gets its
// fastest route given the units before it, but the method isn't complete: on crowded maps it
// can fail even when a joint plan exists.
//
// Throws std::invalid_argument unless N <= unitCount <= countWalkableTiles(grid).
// Returns nullptr if no target is reachable or any unit can't be routed.
std::unique_ptr<std::vector<UnitPlan>> planUnits(const Grid& grid, int unitCount,
                                                 TargetAssignment assignment = TargetAssignment::RoundRobin,
                                                 unsigned seed = 0);

}  // namespace pathfinding
