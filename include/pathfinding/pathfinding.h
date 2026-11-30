/**
 * @file pathfinding.h
 * @brief Single-unit A* and multi-unit space-time A* on a Grid.
 */
#pragma once

#include <memory>
#include <vector>

#include "pathfinding/map.h"
#include "pathfinding/math_utils.h"

namespace pathfinding {

/**
 * @brief Finds the shortest path for one unit with A* and a Manhattan distance heuristic.
 *
 * The unit moves one tile at a time (up, down, left, right), each move costs 1, and it can't
 * enter Elevated tiles or leave the grid.
 *
 * @param grid The map.
 * @param start Starting position.
 * @param target Destination.
 * @return The full path including `start` and `target`, or `nullptr` if no path exists
 *         (including when `start` or `target` is off the grid or on an Elevated tile).
 */
std::unique_ptr<std::vector<Position>> findPath(const Grid& grid, Position start, Position target);

/// @brief The route planned for one unit by planUnits.
struct UnitPlan {
    int unit;                    ///< 0-based unit number, in spawn order.
    int targetId;                ///< Target id; index into `Grid::targetIndices()`.
    Position target;             ///< Location of the unit's target.
    int spawnTime;               ///< Time step the unit appears on the start tile (equals `unit`).
    std::vector<Position> path;  ///< `path[i]` is the position at time `spawnTime + i`; ends at `target`.
};

/**
 * @brief Counts the tiles a unit can stand on.
 * @param grid The map.
 * @return Number of tiles that aren't Elevated (Ground, Start and Target).
 */
int countWalkableTiles(const Grid& grid);

/// @brief How planUnits pairs units with targets.
enum class TargetAssignment {
    RoundRobin,  ///< Unit `k` gets the `(k % N)`-th usable target.
    Random,      ///< Every usable target gets one unit, the rest get random targets, then the order is shuffled.
};

/**
 * @brief Plans routes for several units from the grid's start to its targets.
 *
 * - Targets that can't be reached from the start are skipped, with a warning on stderr.
 *   The remaining N "usable" targets are paired with units according to `assignment`.
 * - Unit `k` spawns on the start tile at time `k`.
 * - Each time step a unit moves one tile up, down, left or right, or waits in place.
 * - No two units share a tile at the same time step or swap tiles in one step.
 * - A unit leaves the grid as soon as it reaches its target.
 *
 * Uses prioritized planning. Units are planned in spawn order with space-time A* (Manhattan
 * heuristic), each avoiding the tiles and moves reserved by earlier units. Each unit gets its
 * fastest route given the units before it, but the method isn't complete: on crowded maps it
 * can fail even when a joint plan exists.
 *
 * @param grid The map.
 * @param unitCount Number of units, M.
 * @param assignment How units are paired with targets.
 * @param seed Seed for TargetAssignment::Random. A given seed gives the same pairing on
 *             every platform.
 * @return One UnitPlan per unit in spawn order, or `nullptr` if no target is reachable or any
 *         unit can't be routed.
 * @throws std::invalid_argument unless `N <= unitCount <= countWalkableTiles(grid)`.
 */
std::unique_ptr<std::vector<UnitPlan>> planUnits(const Grid& grid, int unitCount,
                                                 TargetAssignment assignment = TargetAssignment::RoundRobin,
                                                 unsigned seed = 0);

}  // namespace pathfinding
