#include "pathfinding/map.h"

#include <cmath>
#include <fstream>
#include <sstream>
#include <utility>

#include <nlohmann/json.hpp>

namespace pathfinding {

namespace {

constexpr double kValueTolerance = 1e-6;

bool matches(double value, double expected) {
    return std::fabs(value - expected) < kValueTolerance;
}

// Returns json[key] if it's a positive integer, otherwise throws naming `field`.
std::size_t requirePositiveInt(const nlohmann::json& object, const char* key, const std::string& field) {
    if (!object.contains(key) || !object.at(key).is_number_integer()) {
        throw MapLoadError("map field '" + field + "' is missing or not an integer");
    }
    const auto value = object.at(key).get<long long>();
    if (value <= 0) {
        throw MapLoadError("map field '" + field + "' must be positive, got " + std::to_string(value));
    }
    return static_cast<std::size_t>(value);
}

const nlohmann::json& requireNonEmptyArray(const nlohmann::json& object, const char* key,
                                           const std::string& field) {
    if (!object.is_object() || !object.contains(key) || !object.at(key).is_array() ||
        object.at(key).empty()) {
        throw MapLoadError("map field '" + field + "' is missing or not a non-empty array");
    }
    return object.at(key);
}

std::string formatValue(double value) {
    std::ostringstream out;
    out << value;
    return out.str();
}

MapMetadata readMetadata(const nlohmann::json& map, const nlohmann::json& layer,
                         const nlohmann::json& tileset) {
    MapMetadata metadata;
    metadata.layerName = layer.value("name", "");
    metadata.tilesetName = tileset.value("name", "");
    metadata.tilesetImage = tileset.value("image", "");
    metadata.imageWidth = tileset.value("imagewidth", 0);
    metadata.imageHeight = tileset.value("imageheight", 0);
    metadata.tileWidth = tileset.value("tilewidth", 0);
    metadata.tileHeight = tileset.value("tileheight", 0);
    if (map.contains("canvas") && map.at("canvas").is_object()) {
        const auto& canvas = map.at("canvas");
        metadata.canvasWidth = canvas.value("width", 0);
        metadata.canvasHeight = canvas.value("height", 0);
    }
    return metadata;
}

}  // namespace

std::optional<TileType> tileTypeFromValue(double value) {
    if (matches(value, tile_value::kGround)) return TileType::Ground;
    if (matches(value, tile_value::kElevated)) return TileType::Elevated;
    if (matches(value, tile_value::kStart)) return TileType::Start;
    if (matches(value, tile_value::kTarget)) return TileType::Target;
    return std::nullopt;
}

Grid::Grid(std::vector<std::vector<TileType>> tiles, GridIndex start, std::vector<GridIndex> targets,
           MapMetadata metadata)
    : tiles_(std::move(tiles)),
      width_(tiles_.empty() ? 0 : tiles_.front().size()),
      height_(tiles_.size()),
      start_(start),
      targets_(std::move(targets)),
      metadata_(std::move(metadata)) {}

Grid loadMap(const std::string& path, InvalidTilePolicy policy) {
    std::ifstream file(path);
    if (!file) {
        throw MapLoadError("could not open map file '" + path + "'");
    }

    nlohmann::json map;
    try {
        map = nlohmann::json::parse(file);
    } catch (const nlohmann::json::parse_error& e) {
        throw MapLoadError("map file '" + path + "' is not valid JSON: " + e.what());
    }

    try {
        return parseMap(map, policy);
    } catch (const MapLoadError& e) {
        throw MapLoadError("map file '" + path + "': " + e.what());
    }
}

Grid parseMap(const nlohmann::json& map, InvalidTilePolicy policy) {
    // Structure.
    const auto& layer = requireNonEmptyArray(map, "layers", "layers").at(0);
    const auto& data = requireNonEmptyArray(layer, "data", "layers[0].data");
    const auto& tileset = requireNonEmptyArray(map, "tilesets", "tilesets").at(0);

    // Dimensions.
    const std::size_t width = requirePositiveInt(tileset, "tilewidth", "tilesets[0].tilewidth");
    const std::size_t height = requirePositiveInt(tileset, "tileheight", "tilesets[0].tileheight");

    // Size.
    if (data.size() != width * height) {
        throw MapLoadError("layer data has " + std::to_string(data.size()) + " values, expected " +
                           std::to_string(width * height) + " (" + std::to_string(width) + " x " +
                           std::to_string(height) + ")");
    }

    // Tiles.
    std::vector<std::vector<TileType>> tiles(height, std::vector<TileType>(width, TileType::Ground));
    std::optional<GridIndex> start;
    std::vector<GridIndex> targets;

    for (std::size_t row = 0; row < height; ++row) {
        for (std::size_t col = 0; col < width; ++col) {
            const auto& cell = data.at(row * width + col);
            const std::string where = "row " + std::to_string(row) + ", col " + std::to_string(col);
            if (!cell.is_number()) {
                throw MapLoadError("non-numeric tile value " + cell.dump() + " at " + where);
            }

            const double value = cell.get<double>();
            std::optional<TileType> type = tileTypeFromValue(value);
            if (!type) {
                switch (policy) {
                    case InvalidTilePolicy::TreatAsGround:
                        type = TileType::Ground;
                        break;
                    case InvalidTilePolicy::TreatAsElevated:
                        type = TileType::Elevated;
                        break;
                    case InvalidTilePolicy::Fail:
                        throw MapLoadError("invalid tile value " + formatValue(value) + " at " + where);
                }
            }

            if (*type == TileType::Start) {
                if (start) {
                    throw MapLoadError("multiple start tiles: row " + std::to_string(start->row) +
                                       ", col " + std::to_string(start->col) + " and " + where);
                }
                start = GridIndex{row, col};
            } else if (*type == TileType::Target) {
                targets.push_back(GridIndex{row, col});
            }

            tiles[row][col] = *type;
        }
    }

    // Start / target presence.
    if (!start) {
        throw MapLoadError("map has no start tile (value " + formatValue(tile_value::kStart) + ")");
    }
    if (targets.empty()) {
        throw MapLoadError("map has no target tile (value " + formatValue(tile_value::kTarget) + ")");
    }

    return Grid(std::move(tiles), *start, std::move(targets), readMetadata(map, layer, tileset));
}

}  // namespace pathfinding
