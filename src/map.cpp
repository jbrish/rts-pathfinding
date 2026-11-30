/**
 * @file map.cpp
 * @brief Map file loading, validation, tile value mapping and Grid construction.
 */
#include "pathfinding/map.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <utility>

#include <nlohmann/json.hpp>

namespace pathfinding {

namespace {

/// @brief Largest difference at which a layer value still matches a tile value.
constexpr double kValueTolerance = 1e-6;
/// @brief Name of the only layer that is parsed.
constexpr const char* kWorldLayer = "world";

/// @brief A supported tileset and its tile values.
struct KnownTileset {
    const char* name;      ///< Tileset name as it appears in the map file.
    TilesetValues values;  ///< Its tile values.
};

/// @brief Tilesets with a known value-to-TileType mapping.
constexpr KnownTileset kKnownTilesets[] = {
    {kWoodlandTileset, {-1.0, 3.0, 8.1, 0.5}},
};

/// @brief Looks up a supported tileset by name.
/// @return Its tile values, or `nullptr` if the tileset isn't supported.
const TilesetValues* findTilesetValues(const std::string& name) {
    for (const auto& tileset : kKnownTilesets) {
        if (name == tileset.name) return &tileset.values;
    }
    return nullptr;
}

/// @brief True if `value` is within kValueTolerance of `expected`.
bool matches(double value, double expected) {
    return std::fabs(value - expected) < kValueTolerance;
}

/// @brief Reads `object[key]` as a positive integer.
/// @param object JSON object to read from.
/// @param key Key to read.
/// @param field Field name used in the error message.
/// @throws MapLoadError if the key is missing, not an integer, or not positive.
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

/// @brief Reads `object[key]` as a non-empty array.
/// @param object JSON object to read from.
/// @param key Key to read.
/// @param field Field name used in the error message.
/// @throws MapLoadError if `object` isn't an object or the key is missing, not an array, or empty.
const nlohmann::json& requireNonEmptyArray(const nlohmann::json& object, const char* key,
                                           const std::string& field) {
    if (!object.is_object() || !object.contains(key) || !object.at(key).is_array() ||
        object.at(key).empty()) {
        throw MapLoadError("map field '" + field + "' is missing or not a non-empty array");
    }
    return object.at(key);
}

/// @brief Formats a target id as its map value, for example 1 becomes "0.51".
std::string targetLabel(const TilesetValues& values, int id) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << values.target + id * kTargetIdStep;
    return out.str();
}

/// @brief Formats a grid location as "row R, col C" for error messages.
std::string describe(GridIndex index) {
    return "row " + std::to_string(index.row) + ", col " + std::to_string(index.col);
}

/// @brief Formats a tile value for error messages.
std::string formatValue(double value) {
    std::ostringstream out;
    out << value;
    return out.str();
}

/// @brief Reads the optional descriptive fields from the map, layer and tileset entries.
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

std::optional<TileType> tileTypeFromValue(double value, const std::string& tileset) {
    const TilesetValues* values = findTilesetValues(tileset);
    if (!values) return std::nullopt;
    if (matches(value, values->ground)) return TileType::Ground;
    if (matches(value, values->elevated)) return TileType::Elevated;
    if (matches(value, values->start)) return TileType::Start;
    if (targetIdFromValue(value, tileset)) return TileType::Target;
    return std::nullopt;
}

std::optional<int> targetIdFromValue(double value, const std::string& tileset) {
    const TilesetValues* values = findTilesetValues(tileset);
    if (!values) return std::nullopt;
    for (int id = 0; id < kMaxTargets; ++id) {
        if (matches(value, values->target + id * kTargetIdStep)) return id;
    }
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
    // World layer.
    const nlohmann::json* worldLayer = nullptr;
    for (const auto& layer : requireNonEmptyArray(map, "layers", "layers")) {
        const std::string name = layer.is_object() ? layer.value("name", "") : "";
        if (name == kWorldLayer && !worldLayer) {
            worldLayer = &layer;
        } else {
            std::cout << "Ignoring layer '" << name << "' (only '" << kWorldLayer << "' is parsed)\n";
        }
    }
    if (!worldLayer) {
        throw MapLoadError(std::string("map has no '") + kWorldLayer + "' layer");
    }
    const auto& layer = *worldLayer;
    const auto& data = requireNonEmptyArray(layer, "data", "world.data");
    if (!layer.contains("tileset") || !layer.at("tileset").is_string()) {
        throw MapLoadError("map field 'world.tileset' is missing or not a string");
    }
    const std::string tilesetName = layer.at("tileset").get<std::string>();

    // Tileset: the tilesets entry named by the world layer.
    const nlohmann::json* tilesetEntry = nullptr;
    for (const auto& entry : requireNonEmptyArray(map, "tilesets", "tilesets")) {
        if (entry.is_object() && entry.value("name", "") == tilesetName) {
            tilesetEntry = &entry;
            break;
        }
    }
    if (!tilesetEntry) {
        throw MapLoadError("tileset '" + tilesetName + "' used by the world layer is not in 'tilesets'");
    }
    const auto& tileset = *tilesetEntry;
    const TilesetValues* tileValues = findTilesetValues(tilesetName);
    if (!tileValues) {
        throw MapLoadError("unsupported tileset '" + tilesetName + "'");
    }

    // Dimensions.
    const std::string tilesetField = "tilesets['" + tilesetName + "'].";
    const std::size_t width = requirePositiveInt(tileset, "tilewidth", tilesetField + "tilewidth");
    const std::size_t height = requirePositiveInt(tileset, "tileheight", tilesetField + "tileheight");

    // Size.
    if (data.size() != width * height) {
        throw MapLoadError("layer data has " + std::to_string(data.size()) + " values, expected " +
                           std::to_string(width * height) + " (" + std::to_string(width) + " x " +
                           std::to_string(height) + ")");
    }

    // Tiles.
    std::vector<std::vector<TileType>> tiles(height, std::vector<TileType>(width, TileType::Ground));
    std::optional<GridIndex> start;
    std::vector<std::pair<int, GridIndex>> targets;  // (target id, location)

    for (std::size_t row = 0; row < height; ++row) {
        for (std::size_t col = 0; col < width; ++col) {
            const auto& cell = data.at(row * width + col);
            const std::string where = "row " + std::to_string(row) + ", col " + std::to_string(col);
            if (!cell.is_number()) {
                throw MapLoadError("non-numeric tile value " + cell.dump() + " at " + where);
            }

            const double value = cell.get<double>();
            std::optional<TileType> type = tileTypeFromValue(value, tilesetName);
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
                const int id = *targetIdFromValue(value, tilesetName);
                for (const auto& [otherId, otherIndex] : targets) {
                    if (otherId == id) {
                        throw MapLoadError("duplicate target " + targetLabel(*tileValues, id) + " at " +
                                           describe(otherIndex) + " and " + where);
                    }
                }
                targets.emplace_back(id, GridIndex{row, col});
            }

            tiles[row][col] = *type;
        }
    }

    // Start / target presence.
    if (!start) {
        throw MapLoadError("map has no start tile (value " + formatValue(tileValues->start) + ")");
    }
    if (targets.empty()) {
        throw MapLoadError("map has no target tile (value " + formatValue(tileValues->target) + ")");
    }

    // Target ids must be 0..N-1 so targetIndices()[i] is target id i.
    std::sort(targets.begin(), targets.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<GridIndex> orderedTargets;
    for (std::size_t i = 0; i < targets.size(); ++i) {
        const int expectedId = static_cast<int>(i);
        if (targets[i].first != expectedId) {
            throw MapLoadError("target ids must be consecutive starting at " +
                               targetLabel(*tileValues, 0) + "; missing " +
                               targetLabel(*tileValues, expectedId));
        }
        orderedTargets.push_back(targets[i].second);
    }

    return Grid(std::move(tiles), *start, std::move(orderedTargets), readMetadata(map, layer, tileset));
}

}  // namespace pathfinding
