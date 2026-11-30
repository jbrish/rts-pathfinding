/**
 * @file math_utils.cpp
 * @brief Implementation of the integer sum and Manhattan distance.
 */
#include "pathfinding/math_utils.h"

#include <cstdlib>

namespace pathfinding {

int add(int a, int b) {
    return a + b;
}

int manhattanDistance(Position a, Position b) {
    return std::abs(a.x - b.x) + std::abs(a.y - b.y);
}

}  // namespace pathfinding
