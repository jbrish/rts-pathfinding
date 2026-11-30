/**
 * @file main.cpp
 * @brief `pathfind` command-line program.
 *
 * Usage: `pathfind [map.json] [fail|ground|elevated] [units] [roundrobin|random] [seed]`
 *
 * Loads a map, plans the units, prints their paths and a text map, and writes
 * `data/results/<map>.svg`, `<map>_static.svg` and `<map>.json`.
 */
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "pathfinding/map.h"
#include "pathfinding/pathfinding.h"
#include "pathfinding/visualization.h"

namespace {

/// @brief Parses "fail", "ground" or "elevated", or returns `std::nullopt`.
std::optional<pathfinding::InvalidTilePolicy> parsePolicy(const std::string& arg) {
    if (arg == "fail") return pathfinding::InvalidTilePolicy::Fail;
    if (arg == "ground") return pathfinding::InvalidTilePolicy::TreatAsGround;
    if (arg == "elevated") return pathfinding::InvalidTilePolicy::TreatAsElevated;
    return std::nullopt;
}

/// @brief Parses an integer of at least `minimum`, or returns `std::nullopt`.
std::optional<long long> parseInteger(const std::string& arg, long long minimum) {
    try {
        std::size_t used = 0;
        const long long value = std::stoll(arg, &used);
        if (used == arg.size() && value >= minimum) return value;
    } catch (const std::exception&) {
    }
    return std::nullopt;
}

/// @brief Parses "roundrobin" or "random", or returns `std::nullopt`.
std::optional<pathfinding::TargetAssignment> parseAssignment(const std::string& arg) {
    if (arg == "roundrobin") return pathfinding::TargetAssignment::RoundRobin;
    if (arg == "random") return pathfinding::TargetAssignment::Random;
    return std::nullopt;
}

/// @brief Prints the usage message to stderr.
void printUsage(const char* program) {
    std::cerr << "usage: " << program << " [map.json] [fail|ground|elevated] [units] [roundrobin|random] [seed]\n"
              << "  map.json    map file to load (default: data/maps/default_map.json)\n"
              << "  policy      how to treat unknown tile values (default: fail)\n"
              << "  units       number of units to route (default: number of targets)\n"
              << "  assignment  how units are paired with targets (default: roundrobin)\n"
              << "  seed        seed for random assignment (default: 0)\n";
}

/// @brief Converts a (row, col) grid index to an (x, y) position.
pathfinding::Position toPosition(pathfinding::GridIndex index) {
    return {static_cast<int>(index.col), static_cast<int>(index.row)};
}

}  // namespace

/// @brief Entry point.
/// @return 0 on success (including when no plan is found), 1 if the map can't be loaded or
///         results can't be written, 2 for bad arguments or an out-of-range unit count.
int main(int argc, char* argv[]) {
    if (argc > 6) {
        printUsage(argv[0]);
        return 2;
    }

    const std::string path = argc > 1 ? argv[1] : "data/maps/default_map.json";
    const auto policy = parsePolicy(argc > 2 ? argv[2] : "fail");
    if (!policy) {
        std::cerr << "unknown policy '" << argv[2] << "'\n";
        printUsage(argv[0]);
        return 2;
    }
    std::optional<int> requestedUnits;
    if (argc > 3) {
        const auto units = parseInteger(argv[3], 1);
        if (!units || *units > std::numeric_limits<int>::max()) {
            std::cerr << "units must be a positive integer, got '" << argv[3] << "'\n";
            printUsage(argv[0]);
            return 2;
        }
        requestedUnits = static_cast<int>(*units);
    }
    const auto assignment = parseAssignment(argc > 4 ? argv[4] : "roundrobin");
    if (!assignment) {
        std::cerr << "unknown assignment '" << argv[4] << "'\n";
        printUsage(argv[0]);
        return 2;
    }
    unsigned seed = 0;
    if (argc > 5) {
        const auto parsed = parseInteger(argv[5], 0);
        if (!parsed || *parsed > std::numeric_limits<unsigned>::max()) {
            std::cerr << "seed must be a non-negative integer, got '" << argv[5] << "'\n";
            printUsage(argv[0]);
            return 2;
        }
        seed = static_cast<unsigned>(*parsed);
    }

    try {
        const pathfinding::Grid grid = pathfinding::loadMap(path, *policy);
        const auto& meta = grid.metadata();

        const int unitCount = requestedUnits.value_or(static_cast<int>(grid.targetIndices().size()));
        const pathfinding::Position start = toPosition(grid.startIndex());

        std::cout << "Loaded " << path << "\n"
                  << "  size:     " << grid.width() << " x " << grid.height() << " tiles ("
                  << pathfinding::countWalkableTiles(grid) << " walkable)\n"
                  << "  start:    (" << start.x << ", " << start.y << ") [x, y]\n"
                  << "  targets: ";
        for (std::size_t id = 0; id < grid.targetIndices().size(); ++id) {
            const pathfinding::Position target = toPosition(grid.targetIndices()[id]);
            std::cout << (id == 0 ? " " : ", ") << id << " at (" << target.x << ", " << target.y << ")";
        }
        std::cout << "\n"
                  << "  units:    " << unitCount << ", "
                  << (*assignment == pathfinding::TargetAssignment::Random
                          ? "random assignment (seed " + std::to_string(seed) + ")"
                          : std::string("round-robin assignment"))
                  << "\n"
                  << "  layer:    " << meta.layerName << "\n"
                  << "  tileset:  " << meta.tilesetName << " (" << meta.imageWidth << " x "
                  << meta.imageHeight << ")\n"
                  << "  canvas:   " << meta.canvasWidth << " x " << meta.canvasHeight << "\n";

        std::unique_ptr<std::vector<pathfinding::UnitPlan>> plans;
        try {
            plans = pathfinding::planUnits(grid, unitCount, *assignment, seed);
        } catch (const std::invalid_argument& e) {
            std::cerr << "error: " << e.what() << "\n";
            return 2;
        }

        if (!plans) {
            std::cout << "\nNo plan found for " << unitCount << " units\n";
        } else {
            for (const auto& plan : *plans) {
                int waits = 0;
                for (std::size_t i = 1; i < plan.path.size(); ++i) {
                    if (plan.path[i] == plan.path[i - 1]) ++waits;
                }
                const auto steps = plan.path.size() - 1;
                std::cout << "\nUnit " << plan.unit << " -> target " << plan.targetId << " (" << plan.target.x
                          << ", " << plan.target.y << "): spawn t=" << plan.spawnTime
                          << ", arrive t=" << plan.spawnTime + static_cast<int>(steps) << ", " << steps
                          << " steps (" << waits << " waits)\n ";
                for (std::size_t i = 0; i < plan.path.size(); ++i) {
                    std::cout << (i == 0 ? " " : " -> ") << "(" << plan.path[i].x << ", " << plan.path[i].y << ")";
                }
                std::cout << "\n";
            }
        }
        std::cout << "\n";
        pathfinding::printPaths(std::cout, grid, plans.get());

        // Save the animated SVG, a static SVG, and the movement list as
        // data/results/<map name>.svg, <map name>_static.svg, and <map name>.json.
        const std::string mapName = std::filesystem::path(path).stem().string();
        const std::filesystem::path resultsDir = "data/results";
        std::filesystem::create_directories(resultsDir);
        const auto svgPath = resultsDir / (mapName + ".svg");
        const auto staticSvgPath = resultsDir / (mapName + "_static.svg");
        const auto jsonPath = resultsDir / (mapName + ".json");

        std::ofstream svgFile(svgPath);
        pathfinding::writeSvg(svgFile, grid, plans.get());
        std::ofstream staticSvgFile(staticSvgPath);
        pathfinding::writeSvg(staticSvgFile, grid, plans.get(), false);
        std::ofstream jsonFile(jsonPath);
        pathfinding::writePathsJson(jsonFile, mapName, plans.get());
        if (!svgFile || !staticSvgFile || !jsonFile) {
            std::cerr << "error: could not write results to " << resultsDir << "\n";
            return 1;
        }
        std::cout << "\nSaved " << svgPath.string() << ", " << staticSvgPath.string() << " and "
                  << jsonPath.string() << "\n";
    } catch (const pathfinding::MapLoadError& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
