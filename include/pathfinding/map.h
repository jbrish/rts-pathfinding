#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

namespace pathfinding {

// Kind of tile stored in a Grid cell.
enum class TileType { Ground, Elevated, Start, Target };

// Raw values used for each TileType in the map file's layer data.
// These live outside the enum because C++ enums can't hold fractional values.
namespace tile_value {
constexpr double kGround = -1.0;
constexpr double kElevated = 3.0;
constexpr double kStart = 8.1;
constexpr double kTarget = 0.5;
}  // namespace tile_value

// Maps a raw layer value to its TileType, or std::nullopt if it matches none.
std::optional<TileType> tileTypeFromValue(double value);

// What to do with layer values that don't match any TileType.
enum class InvalidTilePolicy { TreatAsGround, TreatAsElevated, Fail };

struct GridIndex {
    std::size_t row;
    std::size_t col;

    bool operator==(const GridIndex& other) const { return row == other.row && col == other.col; }
    bool operator!=(const GridIndex& other) const { return !(*this == other); }
};

// Descriptive fields from the map file. Optional fields default to "" / 0.
struct MapMetadata {
    std::string layerName;
    std::string tilesetName;
    std::string tilesetImage;
    int imageWidth = 0;
    int imageHeight = 0;
    int tileWidth = 0;
    int tileHeight = 0;
    int canvasWidth = 0;
    int canvasHeight = 0;
};

// Thrown when a map file can't be read or fails validation.
class MapLoadError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// A validated tile grid, indexed [row][col].
class Grid {
public:
    Grid(std::vector<std::vector<TileType>> tiles, GridIndex start, std::vector<GridIndex> targets,
         MapMetadata metadata);

    std::size_t width() const { return width_; }    // number of columns
    std::size_t height() const { return height_; }  // number of rows

    TileType at(std::size_t row, std::size_t col) const { return tiles_.at(row).at(col); }
    const std::vector<std::vector<TileType>>& tiles() const { return tiles_; }

    GridIndex startIndex() const { return start_; }
    const std::vector<GridIndex>& targetIndices() const { return targets_; }

    const MapMetadata& metadata() const { return metadata_; }

private:
    std::vector<std::vector<TileType>> tiles_;
    std::size_t width_;
    std::size_t height_;
    GridIndex start_;
    std::vector<GridIndex> targets_;
    MapMetadata metadata_;
};

// Reads the JSON map file at `path` and parses it with parseMap.
// Throws MapLoadError if the file can't be read, isn't valid JSON, or fails validation.
Grid loadMap(const std::string& path, InvalidTilePolicy policy = InvalidTilePolicy::Fail);

// Validates a parsed map document and builds a Grid from it.
// Grid size is tilesets[0].tilewidth columns x tilesets[0].tileheight rows, filled
// row-major from layers[0].data. Requires exactly one Start and at least one Target.
// Throws MapLoadError on any validation failure.
Grid parseMap(const nlohmann::json& map, InvalidTilePolicy policy = InvalidTilePolicy::Fail);

}  // namespace pathfinding
