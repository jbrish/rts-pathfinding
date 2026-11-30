/**
 * @file math_utils.h
 * @brief Grid positions and distance metrics.
 */
#pragma once

/// @brief All library code for the RTS pathfinder.
namespace pathfinding {

/**
 * @brief A tile position on the grid.
 *
 * `x` is the column and `y` is the row; (0, 0) is the top-left tile.
 */
struct Position {
    int x;  ///< Column index.
    int y;  ///< Row index.

    /// @brief True if both coordinates match.
    bool operator==(const Position& other) const { return x == other.x && y == other.y; }
    /// @brief True if either coordinate differs.
    bool operator!=(const Position& other) const { return !(*this == other); }
};

/**
 * @brief Adds two integers.
 * @param a First addend.
 * @param b Second addend.
 * @return `a + b`.
 */
int add(int a, int b);

/**
 * @brief Manhattan (taxicab) distance between two positions.
 *
 * This is the minimum number of one-tile up/down/left/right moves between the positions on
 * an empty grid, so it never overestimates the true path length. That makes it an
 * admissible A* heuristic.
 *
 * @param a First position.
 * @param b Second position.
 * @return `|a.x - b.x| + |a.y - b.y|`.
 */
int manhattanDistance(Position a, Position b);

}  // namespace pathfinding
