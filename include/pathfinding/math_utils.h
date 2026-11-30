#pragma once

namespace pathfinding {

// A tile position on the grid: x is the column, y is the row.
struct Position {
    int x;
    int y;

    bool operator==(const Position& other) const { return x == other.x && y == other.y; }
    bool operator!=(const Position& other) const { return !(*this == other); }
};

// Returns the sum of a and b.
int add(int a, int b);

// Returns the Manhattan distance |a.x - b.x| + |a.y - b.y| between two positions.
int manhattanDistance(Position a, Position b);

}  // namespace pathfinding
