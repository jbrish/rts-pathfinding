/**
 * @file pathfinding.cpp
 * @brief Single-unit A* and prioritized space-time A* for multiple units.
 */
#include "pathfinding/pathfinding.h"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <limits>
#include <queue>
#include <random>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace pathfinding {

namespace {

/// @brief Parent index of the start cell in single-unit A*.
constexpr int kNoParent = -1;
/// @brief Cost of a cell single-unit A* hasn't reached yet.
constexpr int kUnreached = std::numeric_limits<int>::max();

/// @brief One-tile moves: up, down, left, right.
constexpr Position kMoves[] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};

/// @brief Single-unit A* open-set entry.
struct OpenNode {
    int f;      ///< g + h.
    int h;      ///< Heuristic distance to the target.
    int index;  ///< Cell index, y * width + x.
};

/// @brief Orders OpenNode so the lowest f comes first, breaking ties by lowest h.
struct WorseThan {
    /// @brief True if `a` should be expanded after `b`.
    bool operator()(const OpenNode& a, const OpenNode& b) const {
        if (a.f != b.f) return a.f > b.f;
        return a.h > b.h;
    }
};

/// @brief True if `p` is inside the grid.
bool isOnGrid(const Grid& grid, Position p) {
    return p.x >= 0 && p.y >= 0 && static_cast<std::size_t>(p.x) < grid.width() &&
           static_cast<std::size_t>(p.y) < grid.height();
}

/// @brief True if `p` is inside the grid and not Elevated.
bool isWalkable(const Grid& grid, Position p) {
    return isOnGrid(grid, p) &&
           grid.at(static_cast<std::size_t>(p.y), static_cast<std::size_t>(p.x)) != TileType::Elevated;
}

/// @brief Converts a (row, col) grid index to an (x, y) position.
Position toPosition(GridIndex index) {
    return {static_cast<int>(index.col), static_cast<int>(index.row)};
}

/// @brief Tiles and moves claimed by already-planned units, keyed by time step.
class ReservationTable {
public:
    /// @param cellCount Number of cells in the grid (width * height).
    explicit ReservationTable(long long cellCount) : cellCount_(cellCount) {}

    /// @brief Reserves a unit's cell at each time step from `spawnTime`, and the moves between them.
    void reserve(const std::vector<int>& cells, int spawnTime) {
        for (std::size_t i = 0; i < cells.size(); ++i) {
            const long long t = spawnTime + static_cast<long long>(i);
            vertices_.insert(vertexKey(t, cells[i]));
            if (i > 0 && cells[i] != cells[i - 1]) {
                edges_.insert(edgeKey(t, cells[i - 1], cells[i]));
            }
            lastTime_ = std::max(lastTime_, static_cast<int>(t));
        }
    }

    /// @brief True if some unit is on `cell` at time `t`.
    bool isOccupied(int t, int cell) const { return vertices_.count(vertexKey(t, cell)) > 0; }

    /// @brief True if some unit moves from `from` to `to`, arriving at time `t`.
    bool hasMove(int t, int from, int to) const { return edges_.count(edgeKey(t, from, to)) > 0; }

    /// @brief Latest reserved time step.
    int lastTime() const { return lastTime_; }

private:
    long long vertexKey(long long t, int cell) const { return t * cellCount_ + cell; }
    long long edgeKey(long long t, int from, int to) const {
        return (t * cellCount_ + from) * cellCount_ + to;
    }

    long long cellCount_;
    std::unordered_set<long long> vertices_;
    std::unordered_set<long long> edges_;
    int lastTime_ = 0;
};

/// @brief Space-time A* open-set entry: a cell at a time step.
struct TimedNode {
    int f;     ///< g + h, where g is time since spawn.
    int h;     ///< Heuristic distance to the target.
    int t;     ///< Time step.
    int cell;  ///< Cell index, y * width + x.
};

/// @brief Orders TimedNode so the lowest f comes first, breaking ties by lowest h.
struct TimedWorseThan {
    /// @brief True if `a` should be expanded after `b`.
    bool operator()(const TimedNode& a, const TimedNode& b) const {
        if (a.f != b.f) return a.f > b.f;
        return a.h > b.h;
    }
};

/// @brief Space-time A* for one unit, avoiding earlier units' reservations.
///
/// The start tile is kept free at each later unit's spawn time (up to `lastSpawnTime`).
///
/// @return The cell at each time step from `spawnTime` until the unit reaches `targetCell`,
///         or an empty vector if it can't arrive by time `horizon`.
std::vector<int> planUnit(const Grid& grid, const ReservationTable& reservations, int startCell,
                          int targetCell, int spawnTime, int lastSpawnTime, int horizon) {
    const int width = static_cast<int>(grid.width());
    const long long cellCount = static_cast<long long>(grid.width() * grid.height());
    const auto toPos = [width](int cell) { return Position{cell % width, cell / width}; };
    const auto stateKey = [cellCount](int t, int cell) { return t * cellCount + cell; };
    const Position target = toPos(targetCell);

    // A later unit spawns on the start tile at each time in (spawnTime, lastSpawnTime].
    const auto isSpawnSlot = [&](int t, int cell) {
        return cell == startCell && t > spawnTime && t <= lastSpawnTime;
    };

    std::priority_queue<TimedNode, std::vector<TimedNode>, TimedWorseThan> open;
    std::unordered_set<long long> closed;
    std::unordered_map<long long, long long> cameFrom;

    const int startH = manhattanDistance(toPos(startCell), target);
    open.push({startH, startH, spawnTime, startCell});

    while (!open.empty()) {
        const TimedNode current = open.top();
        open.pop();
        const long long currentKey = stateKey(current.t, current.cell);
        if (!closed.insert(currentKey).second) continue;

        if (current.cell == targetCell) {
            std::vector<int> cells;
            for (long long key = currentKey;; key = cameFrom.at(key)) {
                cells.push_back(static_cast<int>(key % cellCount));
                if (key == stateKey(spawnTime, startCell)) break;
            }
            std::reverse(cells.begin(), cells.end());
            return cells;
        }
        if (current.t >= horizon) continue;

        const Position pos = toPos(current.cell);
        const int nextT = current.t + 1;
        // Wait in place, then up, down, left, right.
        const Position steps[] = {{0, 0}, kMoves[0], kMoves[1], kMoves[2], kMoves[3]};
        for (const Position& step : steps) {
            const Position next{pos.x + step.x, pos.y + step.y};
            if (!isWalkable(grid, next)) continue;
            const int nextCell = next.y * width + next.x;

            if (reservations.isOccupied(nextT, nextCell) || isSpawnSlot(nextT, nextCell)) continue;
            if (nextCell != current.cell && reservations.hasMove(nextT, nextCell, current.cell)) {
                continue;  // would swap tiles with another unit
            }

            const long long nextKey = stateKey(nextT, nextCell);
            if (closed.count(nextKey)) continue;
            cameFrom.emplace(nextKey, currentKey);

            const int h = manhattanDistance(next, target);
            open.push({nextT - spawnTime + h, h, nextT, nextCell});
        }
    }
    return {};
}

/// @brief Picks a target id for each unit.
///
/// Uses only `std::mt19937`, whose output is fixed by the C++ standard, so a seed gives the
/// same assignment on every platform.
///
/// @param unitCount Number of units.
/// @param targetIds Usable target ids; each gets at least one unit when `unitCount >= targetIds.size()`.
/// @param assignment Round-robin or random pairing.
/// @param seed Seed for random pairing.
/// @return Target id for each unit, in spawn order.
std::vector<int> assignTargets(int unitCount, const std::vector<int>& targetIds, TargetAssignment assignment,
                               unsigned seed) {
    const auto targetCount = static_cast<int>(targetIds.size());
    std::vector<int> result;
    result.reserve(static_cast<std::size_t>(unitCount));
    if (assignment == TargetAssignment::RoundRobin) {
        for (int unit = 0; unit < unitCount; ++unit) result.push_back(targetIds[unit % targetCount]);
        return result;
    }

    std::mt19937 rng(seed);
    const auto randomBelow = [&rng](int n) { return static_cast<int>(rng() % static_cast<unsigned>(n)); };
    result = targetIds;  // every target gets at least one unit
    while (static_cast<int>(result.size()) < unitCount) result.push_back(targetIds[randomBelow(targetCount)]);
    for (int i = unitCount - 1; i > 0; --i) std::swap(result[i], result[randomBelow(i + 1)]);  // Fisher-Yates
    return result;
}

}  // namespace

std::unique_ptr<std::vector<Position>> findPath(const Grid& grid, Position start, Position target) {
    if (!isWalkable(grid, start) || !isWalkable(grid, target)) {
        return nullptr;
    }

    const int width = static_cast<int>(grid.width());
    const auto cellCount = grid.width() * grid.height();
    const auto toIndex = [width](Position p) { return p.y * width + p.x; };
    const auto toPosition = [width](int index) { return Position{index % width, index / width}; };

    std::vector<int> gScore(cellCount, kUnreached);
    std::vector<int> cameFrom(cellCount, kNoParent);
    std::vector<bool> closed(cellCount, false);
    std::priority_queue<OpenNode, std::vector<OpenNode>, WorseThan> open;

    const int startIndex = toIndex(start);
    const int targetIndex = toIndex(target);
    const int startH = manhattanDistance(start, target);
    gScore[startIndex] = 0;
    open.push({startH, startH, startIndex});

    while (!open.empty()) {
        const OpenNode current = open.top();
        open.pop();
        if (closed[current.index]) continue;  // stale entry; a cheaper one was already expanded
        closed[current.index] = true;

        if (current.index == targetIndex) {
            auto path = std::make_unique<std::vector<Position>>();
            for (int i = targetIndex; i != kNoParent; i = cameFrom[i]) {
                path->push_back(toPosition(i));
            }
            std::reverse(path->begin(), path->end());
            return path;
        }

        const Position currentPos = toPosition(current.index);
        for (const Position& move : kMoves) {
            const Position next{currentPos.x + move.x, currentPos.y + move.y};
            if (!isWalkable(grid, next)) continue;

            const int nextIndex = toIndex(next);
            if (closed[nextIndex]) continue;

            const int tentativeG = gScore[current.index] + 1;
            if (tentativeG < gScore[nextIndex]) {
                gScore[nextIndex] = tentativeG;
                cameFrom[nextIndex] = current.index;
                const int h = manhattanDistance(next, target);
                open.push({tentativeG + h, h, nextIndex});
            }
        }
    }

    return nullptr;
}

int countWalkableTiles(const Grid& grid) {
    int count = 0;
    for (const auto& row : grid.tiles()) {
        for (TileType tile : row) {
            if (tile != TileType::Elevated) ++count;
        }
    }
    return count;
}

std::unique_ptr<std::vector<UnitPlan>> planUnits(const Grid& grid, int unitCount, TargetAssignment assignment,
                                                 unsigned seed) {
    const auto& targets = grid.targetIndices();
    const Position start = toPosition(grid.startIndex());

    // Usable targets: those reachable from the start.
    std::vector<int> usableTargets;
    for (std::size_t id = 0; id < targets.size(); ++id) {
        const Position target = toPosition(targets[id]);
        if (findPath(grid, start, target)) {
            usableTargets.push_back(static_cast<int>(id));
        } else {
            std::cerr << "warning: target " << id << " at (" << target.x << ", " << target.y
                      << ") can't be reached from the start; skipping it\n";
        }
    }

    const int targetCount = static_cast<int>(usableTargets.size());
    const int walkable = countWalkableTiles(grid);
    if (unitCount < targetCount || unitCount > walkable) {
        throw std::invalid_argument("unit count must be between the number of reachable targets (" +
                                    std::to_string(targetCount) + ") and the number of walkable tiles (" +
                                    std::to_string(walkable) + "), got " + std::to_string(unitCount));
    }
    if (targetCount == 0) return nullptr;
    const std::vector<int> unitTargets = assignTargets(unitCount, usableTargets, assignment, seed);

    const int width = static_cast<int>(grid.width());
    const auto toCell = [width](Position p) { return p.y * width + p.x; };
    const auto toPos = [width](int cell) { return Position{cell % width, cell / width}; };
    const int lastSpawnTime = unitCount - 1;

    ReservationTable reservations(static_cast<long long>(grid.width() * grid.height()));
    auto plans = std::make_unique<std::vector<UnitPlan>>();
    for (int unit = 0; unit < unitCount; ++unit) {
        const int targetId = unitTargets[static_cast<std::size_t>(unit)];
        const Position target = toPosition(targets[static_cast<std::size_t>(targetId)]);

        // Once every reservation has ended the grid is empty, so a reachable target can be
        // reached within `walkable` more steps.
        const int horizon = std::max(reservations.lastTime(), lastSpawnTime) + walkable;
        const std::vector<int> cells = planUnit(grid, reservations, toCell(start), toCell(target), unit,
                                                lastSpawnTime, horizon);
        if (cells.empty()) return nullptr;

        reservations.reserve(cells, unit);
        UnitPlan plan{unit, targetId, target, unit, {}};
        plan.path.reserve(cells.size());
        for (int cell : cells) plan.path.push_back(toPos(cell));
        plans->push_back(std::move(plan));
    }
    return plans;
}

}  // namespace pathfinding
