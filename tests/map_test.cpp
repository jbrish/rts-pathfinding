/**
 * @file map_test.cpp
 * @brief Tests for tileTypeFromValue() and parseMap().
 */
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "pathfinding/map.h"

using nlohmann::json;
using pathfinding::Grid;
using pathfinding::GridIndex;
using pathfinding::kWoodlandTileset;
using pathfinding::MapLoadError;
using pathfinding::parseMap;
using pathfinding::TileType;
using pathfinding::tileTypeFromValue;

namespace {

/// @brief A "world" layer using the woodland tileset with the given data.
json worldLayer(const std::vector<double>& data) {
    return {{"name", "world"}, {"tileset", kWoodlandTileset}, {"data", data}};
}

/// @brief A woodland tileset entry with the given grid size.
json woodlandTileset(int width, int height) {
    return {{"name", kWoodlandTileset},
            {"image", kWoodlandTileset},
            {"imagewidth", 512},
            {"imageheight", 512},
            {"tilewidth", width},
            {"tileheight", height}};
}

/// @brief Builds a map document in the default_map.json format with a single "world" layer.
json makeMap(const std::vector<double>& data, int width, int height) {
    return {{"layers", json::array({worldLayer(data)})},
            {"tilesets", json::array({woodlandTileset(width, height)})}};
}

/// @brief 3 columns x 2 rows: start at (0,1), target at (1,2).
json validMap() {
    return makeMap({-1, 8.1, 3,
                    3, -1, 0.5},
                   3, 2);
}

}  // namespace

// ---- tileTypeFromValue ----

TEST(TileTypeFromValueTest, MapsKnownValues) {
    EXPECT_EQ(tileTypeFromValue(-1, kWoodlandTileset), TileType::Ground);
    EXPECT_EQ(tileTypeFromValue(3, kWoodlandTileset), TileType::Elevated);
    EXPECT_EQ(tileTypeFromValue(8.1, kWoodlandTileset), TileType::Start);
    EXPECT_EQ(tileTypeFromValue(0.5, kWoodlandTileset), TileType::Target);
}

TEST(TileTypeFromValueTest, MatchesWithinTolerance) {
    EXPECT_EQ(tileTypeFromValue(8.1 + 5e-7, kWoodlandTileset), TileType::Start);
    EXPECT_EQ(tileTypeFromValue(0.5 - 5e-7, kWoodlandTileset), TileType::Target);
    EXPECT_EQ(tileTypeFromValue(8.1 + 2e-6, kWoodlandTileset), std::nullopt);
    EXPECT_EQ(tileTypeFromValue(0.5 - 2e-6, kWoodlandTileset), std::nullopt);
}

TEST(TileTypeFromValueTest, UnknownValuesReturnNothing) {
    EXPECT_EQ(tileTypeFromValue(0, kWoodlandTileset), std::nullopt);
    EXPECT_EQ(tileTypeFromValue(7, kWoodlandTileset), std::nullopt);
    EXPECT_EQ(tileTypeFromValue(8.3, kWoodlandTileset), std::nullopt);
}

// ---- parseMap ----

TEST(ParseMapTest, NonSquareGrid) {
    const Grid grid = parseMap(validMap());

    EXPECT_EQ(grid.width(), 3u);
    EXPECT_EQ(grid.height(), 2u);
    ASSERT_EQ(grid.tiles().size(), 2u);
    ASSERT_EQ(grid.tiles()[0].size(), 3u);

    EXPECT_EQ(grid.at(0, 0), TileType::Ground);
    EXPECT_EQ(grid.at(0, 1), TileType::Start);
    EXPECT_EQ(grid.at(0, 2), TileType::Elevated);
    EXPECT_EQ(grid.at(1, 0), TileType::Elevated);
    EXPECT_EQ(grid.at(1, 1), TileType::Ground);
    EXPECT_EQ(grid.at(1, 2), TileType::Target);

    EXPECT_EQ(grid.startIndex(), (GridIndex{0, 1}));
    EXPECT_EQ(grid.targetIndices(), (std::vector<GridIndex>{{1, 2}}));
}

TEST(ParseMapTest, UsesWorldLayer) {
    // "background" comes first and has different data; only "world" should be parsed.
    json map = validMap();
    map["layers"] = json::array({{{"name", "background"}, {"data", {3, 3, 3, 3, 3, 3}}},
                                 worldLayer({0.5, -1, -1,
                                             -1, -1, 8.1})});

    const Grid grid = parseMap(map);
    EXPECT_EQ(grid.startIndex(), (GridIndex{1, 2}));
    EXPECT_EQ(grid.targetIndices(), (std::vector<GridIndex>{{0, 0}}));
    EXPECT_EQ(grid.at(0, 1), TileType::Ground);
}

TEST(ParseMapTest, MissingWorldLayerThrows) {
    json map = validMap();
    map["layers"][0]["name"] = "background";
    EXPECT_THROW(parseMap(map), MapLoadError);
}

TEST(ParseMapTest, MissingMapDataThrows) {
    json map = validMap();
    map["layers"][0].erase("data");
    EXPECT_THROW(parseMap(map), MapLoadError);
}

TEST(ParseMapTest, MissingTilesetThrows) {
    json noTilesets = validMap();
    noTilesets.erase("tilesets");
    EXPECT_THROW(parseMap(noTilesets), MapLoadError);

    json unlistedTileset = validMap();
    unlistedTileset["tilesets"][0]["name"] = "MapEditor Tileset_desert.png";
    EXPECT_THROW(parseMap(unlistedTileset), MapLoadError);
}

TEST(ParseMapTest, MissingGridSizeThrows) {
    json noWidth = validMap();
    noWidth["tilesets"][0].erase("tilewidth");
    EXPECT_THROW(parseMap(noWidth), MapLoadError);

    json noHeight = validMap();
    noHeight["tilesets"][0].erase("tileheight");
    EXPECT_THROW(parseMap(noHeight), MapLoadError);
}

TEST(ParseMapTest, MultipleStartsThrows) {
    EXPECT_THROW(parseMap(makeMap({8.1, 8.1, 0.5}, 3, 1)), MapLoadError);
}

TEST(ParseMapTest, NoStartThrows) {
    EXPECT_THROW(parseMap(makeMap({-1, 3, 0.5}, 3, 1)), MapLoadError);
}

TEST(ParseMapTest, NoTargetThrows) {
    EXPECT_THROW(parseMap(makeMap({-1, 3, 8.1}, 3, 1)), MapLoadError);
}

TEST(ParseMapTest, InvalidTileDefaultsToFail) {
    // No policy argument: an unknown tile value must throw rather than be converted.
    EXPECT_THROW(parseMap(makeMap({8.1, 0.5, 7}, 3, 1)), MapLoadError);
}
