/**
 * @file pathfinding_test.cpp
 * @brief Tests for findPath().
 */
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "pathfinding/pathfinding.h"

using pathfinding::findPath;
using pathfinding::Grid;
using pathfinding::GridIndex;
using pathfinding::manhattanDistance;
using pathfinding::Position;
using pathfinding::TileType;

namespace {

/// @brief Builds a Grid from rows of characters: '.' ground, '#' elevated, 'S' start, 'T' target.
Grid makeGrid(const std::vector<std::string>& rows) {
    std::vector<std::vector<TileType>> tiles;
    GridIndex start{0, 0};
    std::vector<GridIndex> targets;
    for (std::size_t row = 0; row < rows.size(); ++row) {
        std::vector<TileType> line;
        for (std::size_t col = 0; col < rows[row].size(); ++col) {
            switch (rows[row][col]) {
                case '#': line.push_back(TileType::Elevated); break;
                case 'S': line.push_back(TileType::Start); start = {row, col}; break;
                case 'T': line.push_back(TileType::Target); targets.push_back({row, col}); break;
                default: line.push_back(TileType::Ground); break;
            }
        }
        tiles.push_back(line);
    }
    return Grid(tiles, start, targets, {});
}

/// @brief Converts a (row, col) grid index to an (x, y) position.
Position toPosition(GridIndex index) {
    return {static_cast<int>(index.col), static_cast<int>(index.row)};
}

}  // namespace

TEST(FindPathTest, ReturnsNullWhenTargetEnclosed) {
    const Grid grid = makeGrid({
        "S.....",
        "...#..",
        "..#T#.",
        "...#..",
    });

    EXPECT_EQ(findPath(grid, toPosition(grid.startIndex()), toPosition(grid.targetIndices()[0])),
              nullptr);
}

TEST(FindPathTest, OpenGridPathMatchesManhattanDistance) {
    const Grid grid = makeGrid({
        ".......",
        ".S.....",
        ".......",
        ".......",
        ".....T.",
    });
    const Position start = toPosition(grid.startIndex());
    const Position target = toPosition(grid.targetIndices()[0]);

    const auto path = findPath(grid, start, target);

    ASSERT_NE(path, nullptr);
    EXPECT_EQ(static_cast<int>(path->size()) - 1, manhattanDistance(start, target));
    EXPECT_EQ(path->front(), start);
    EXPECT_EQ(path->back(), target);
}
