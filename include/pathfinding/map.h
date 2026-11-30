/**
 * @file map.h
 * @brief Loading and validating RiskyLab Tilemap Editor maps into a Grid.
 */
#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

namespace pathfinding {

/// @brief Kind of tile stored in a Grid cell.
enum class TileType {
    Ground,    ///< Walkable tile.
    Elevated,  ///< Impassable tile.
    Start,     ///< The single tile where units spawn (walkable).
    Target,    ///< A destination tile (walkable).
};

/// @brief Name of the woodland tileset, currently the only tileset with a known value mapping.
constexpr const char* kWoodlandTileset = "MapEditor Tileset_woodland.png";

/**
 * @brief Raw layer-data values for each TileType within one tileset.
 *
 * These live outside TileType because C++ enums can't hold fractional values.
 * `target` is the value of target id 0; target id `k` has value
 * `target + k * kTargetIdStep` (for example 0.50, 0.51 and 0.52 for ids 0, 1 and 2).
 */
struct TilesetValues {
    double ground;    ///< Value of a Ground tile.
    double elevated;  ///< Value of an Elevated tile.
    double start;     ///< Value of the Start tile.
    double target;    ///< Value of target id 0.
};

/// @brief Difference between the values of consecutive target ids (0.50, 0.51, ...).
constexpr double kTargetIdStep = 0.01;

/// @brief Maximum number of distinct targets (ids 0 to 9, one decimal digit).
constexpr int kMaxTargets = 10;

/**
 * @brief Maps a raw layer value to its TileType.
 * @param value Raw value from the layer data; matched within 1e-6.
 * @param tileset Name of the tileset the layer uses.
 * @return The matching TileType, or `std::nullopt` if the value matches no TileType or the
 *         tileset is unsupported.
 */
std::optional<TileType> tileTypeFromValue(double value, const std::string& tileset);

/**
 * @brief Extracts the target id encoded by a target value.
 * @param value Raw value from the layer data; matched within 1e-6.
 * @param tileset Name of the tileset the layer uses.
 * @return The target id in `[0, kMaxTargets)`, or `std::nullopt` if the value isn't a
 *         target value or the tileset is unsupported.
 */
std::optional<int> targetIdFromValue(double value, const std::string& tileset);

/// @brief What parseMap does with layer values that don't match any TileType.
enum class InvalidTilePolicy {
    TreatAsGround,    ///< Store the tile as Ground.
    TreatAsElevated,  ///< Store the tile as Elevated.
    Fail,             ///< Throw MapLoadError naming the value and its row/column.
};

/// @brief Location of a tile inside a Grid, as (row, column).
struct GridIndex {
    std::size_t row;  ///< Row index (0 = top).
    std::size_t col;  ///< Column index (0 = left).

    /// @brief True if both row and column match.
    bool operator==(const GridIndex& other) const { return row == other.row && col == other.col; }
    /// @brief True if row or column differs.
    bool operator!=(const GridIndex& other) const { return !(*this == other); }
};

/// @brief Descriptive fields read from the map file. Optional fields default to "" or 0.
struct MapMetadata {
    std::string layerName;     ///< Name of the parsed layer ("world").
    std::string tilesetName;   ///< Name of the tileset the layer uses.
    std::string tilesetImage;  ///< Image file of that tileset.
    int imageWidth = 0;        ///< Tileset image width in pixels.
    int imageHeight = 0;       ///< Tileset image height in pixels.
    int tileWidth = 0;         ///< `tilewidth` field; also the grid's column count.
    int tileHeight = 0;        ///< `tileheight` field; also the grid's row count.
    int canvasWidth = 0;       ///< Canvas width in pixels (not used for sizing).
    int canvasHeight = 0;      ///< Canvas height in pixels (not used for sizing).
};

/// @brief Thrown when a map file can't be read or fails validation.
class MapLoadError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @brief A validated tile grid, indexed `[row][col]`.
 *
 * Built by parseMap, or directly from tiles (for example in tests).
 */
class Grid {
public:
    /**
     * @brief Creates a grid from already-validated data.
     * @param tiles Tiles indexed `[row][col]`; every row must have the same length.
     * @param start Location of the Start tile.
     * @param targets Target locations ordered by target id.
     * @param metadata Descriptive fields from the map file.
     */
    Grid(std::vector<std::vector<TileType>> tiles, GridIndex start, std::vector<GridIndex> targets,
         MapMetadata metadata);

    /// @brief Number of columns.
    std::size_t width() const { return width_; }
    /// @brief Number of rows.
    std::size_t height() const { return height_; }

    /**
     * @brief Tile at a location.
     * @throws std::out_of_range if the location is outside the grid.
     */
    TileType at(std::size_t row, std::size_t col) const { return tiles_.at(row).at(col); }
    /// @brief All tiles, indexed `[row][col]`.
    const std::vector<std::vector<TileType>>& tiles() const { return tiles_; }

    /// @brief Location of the Start tile.
    GridIndex startIndex() const { return start_; }
    /// @brief Target locations ordered by target id: `targetIndices()[i]` is target id `i`.
    const std::vector<GridIndex>& targetIndices() const { return targets_; }

    /// @brief Descriptive fields from the map file.
    const MapMetadata& metadata() const { return metadata_; }

private:
    std::vector<std::vector<TileType>> tiles_;
    std::size_t width_;
    std::size_t height_;
    GridIndex start_;
    std::vector<GridIndex> targets_;
    MapMetadata metadata_;
};

/**
 * @brief Reads a JSON map file and builds a Grid from it with parseMap.
 * @param path Path to the map file.
 * @param policy What to do with unknown tile values.
 * @return The validated grid.
 * @throws MapLoadError if the file can't be read, isn't valid JSON, or fails validation.
 *         The message starts with the file path.
 */
Grid loadMap(const std::string& path, InvalidTilePolicy policy = InvalidTilePolicy::Fail);

/**
 * @brief Validates a parsed map document and builds a Grid from it.
 *
 * - Reads the layer named "world" and prints `Ignoring layer '<name>'` for every other layer.
 * - Uses the `tilesets` entry whose `name` matches that layer's `tileset` field; the tileset
 *   must be supported (see kWoodlandTileset).
 * - The grid has `tilewidth` columns and `tileheight` rows, filled row by row from the
 *   layer's `data`, which must have exactly `tilewidth * tileheight` values.
 * - Requires exactly one Start and at least one Target. Target ids must be unique and
 *   consecutive from 0 (0.50, 0.51, ...).
 *
 * @param map Parsed map document in the RiskyLab Tilemap Editor format.
 * @param policy What to do with unknown tile values.
 * @return The validated grid.
 * @throws MapLoadError on any validation failure, with a descriptive message.
 */
Grid parseMap(const nlohmann::json& map, InvalidTilePolicy policy = InvalidTilePolicy::Fail);

}  // namespace pathfinding
