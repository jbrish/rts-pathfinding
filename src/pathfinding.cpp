#include "pathfinding/pathfinding.h"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <queue>
#include <string>

namespace pathfinding {

namespace {

constexpr int kNoParent = -1;
constexpr int kUnreached = std::numeric_limits<int>::max();

// Up, down, left, right.
constexpr Position kMoves[] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};

struct OpenNode {
    int f;      // g + h
    int h;      // heuristic distance to target
    int index;  // y * width + x
};

// Orders the priority queue so the lowest f comes first, breaking ties by lowest h.
struct WorseThan {
    bool operator()(const OpenNode& a, const OpenNode& b) const {
        if (a.f != b.f) return a.f > b.f;
        return a.h > b.h;
    }
};

bool isOnGrid(const Grid& grid, Position p) {
    return p.x >= 0 && p.y >= 0 && static_cast<std::size_t>(p.x) < grid.width() &&
           static_cast<std::size_t>(p.y) < grid.height();
}

bool isWalkable(const Grid& grid, Position p) {
    return isOnGrid(grid, p) &&
           grid.at(static_cast<std::size_t>(p.y), static_cast<std::size_t>(p.x)) != TileType::Elevated;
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

void printPath(std::ostream& out, const Grid& grid, const std::vector<Position>* path) {
    std::vector<std::string> rows(grid.height(), std::string(grid.width(), ' '));
    for (std::size_t row = 0; row < grid.height(); ++row) {
        for (std::size_t col = 0; col < grid.width(); ++col) {
            switch (grid.at(row, col)) {
                case TileType::Ground: rows[row][col] = ' '; break;
                case TileType::Elevated: rows[row][col] = 'X'; break;
                case TileType::Start: rows[row][col] = 'S'; break;
                case TileType::Target: rows[row][col] = 'T'; break;
            }
        }
    }

    if (path) {
        for (const Position& p : *path) {
            if (!isOnGrid(grid, p)) continue;
            char& cell = rows[static_cast<std::size_t>(p.y)][static_cast<std::size_t>(p.x)];
            if (cell == ' ') cell = 'O';
        }
    }

    const std::string border(grid.width() + 2, '-');
    out << border << '\n';
    for (const auto& row : rows) {
        out << '|' << row << "|\n";
    }
    out << border << '\n';
}

}  // namespace pathfinding
