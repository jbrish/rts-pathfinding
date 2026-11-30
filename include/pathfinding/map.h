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

// Tilesets with a known value-to-TileType mapping.
constexpr const char* kWoodlandTileset = "MapEditor Tileset_woodland.png";

// Raw layer-data values for each TileType within one tileset.
// These live outside the enum because C++ enums can't hold fractional values.
// `target` is the base value of target id 0; target id k has value target + k * kTargetIdStep
// (e.g. 0.50, 0.51, 0.52 for ids 0, 1, 2).
struct TilesetValues {
    double ground;
    double elevated;
    double start;
    double target;
};

constexpr double kTargetIdStep = 0.01;
constexpr int kMaxTargets = 10;

// Maps a raw layer value to its TileType for the given tileset (matching within 1e-6).
// Returns std::nullopt if the value matches no TileType or the tileset is unsupported.
std::optional<TileType> tileTypeFromValue(double value, const std::string& tileset);

// Returns the target id (0..kMaxTargets-1) encoded by a target value for the given tileset,
// or std::nullopt if the value isn't a target value or the tileset is unsupported.
std::optional<int> targetIdFromValue(double value, const std::string& tileset);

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
    // Target locations ordered by target id: targetIndices()[i] is target id i.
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
// Reads the layer named "world" (printing a message for any other layers) and the
// tilesets entry whose name matches that layer's "tileset". Grid size is that tileset's
// tilewidth columns x tileheight rows, filled row-major from the world layer's data.
// Requires a supported tileset, exactly one Start, and at least one Target. Target ids
// must be unique and consecutive from id 0 (0.50, 0.51, ...).
// Throws MapLoadError on any validation failure.
Grid parseMap(const nlohmann::json& map, InvalidTilePolicy policy = InvalidTilePolicy::Fail);

}  // namespace pathfinding
