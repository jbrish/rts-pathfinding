#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "pathfinding/map.h"
#include "pathfinding/pathfinding.h"
#include "pathfinding/visualization.h"

namespace {

std::optional<pathfinding::InvalidTilePolicy> parsePolicy(const std::string& arg) {
    if (arg == "fail") return pathfinding::InvalidTilePolicy::Fail;
    if (arg == "ground") return pathfinding::InvalidTilePolicy::TreatAsGround;
    if (arg == "elevated") return pathfinding::InvalidTilePolicy::TreatAsElevated;
    return std::nullopt;
}

void printUsage(const char* program) {
    std::cerr << "usage: " << program << " [map.json] [fail|ground|elevated]\n"
              << "  map.json  map file to load (default: data/maps/default_map.json)\n"
              << "  policy    how to treat unknown tile values (default: fail)\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc > 3) {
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

    try {
        const pathfinding::Grid grid = pathfinding::loadMap(path, *policy);
        const auto& meta = grid.metadata();

        std::cout << "Loaded " << path << "\n"
                  << "  size:    " << grid.width() << " x " << grid.height() << " tiles\n"
                  << "  start:   (" << grid.startIndex().row << ", " << grid.startIndex().col << ")\n"
                  << "  targets:";
        for (const auto& target : grid.targetIndices()) {
            std::cout << " (" << target.row << ", " << target.col << ")";
        }
        std::cout << "\n"
                  << "  layer:   " << meta.layerName << "\n"
                  << "  tileset: " << meta.tilesetName << " (" << meta.imageWidth << " x "
                  << meta.imageHeight << ")\n"
                  << "  canvas:  " << meta.canvasWidth << " x " << meta.canvasHeight << "\n";

        const auto toPosition = [](pathfinding::GridIndex index) {
            return pathfinding::Position{static_cast<int>(index.col), static_cast<int>(index.row)};
        };
        const pathfinding::Position start = toPosition(grid.startIndex());
        std::vector<pathfinding::PathResult> results;
        for (const auto& targetIndex : grid.targetIndices()) {
            const pathfinding::Position target = toPosition(targetIndex);
            std::cout << "\nPath from (" << start.x << ", " << start.y << ") to (" << target.x << ", "
                      << target.y << ") [x, y]: ";

            auto route = pathfinding::findPath(grid, start, target);
            if (!route) {
                std::cout << "no path\n";
            } else {
                std::cout << route->size() - 1 << " moves\n ";
                for (std::size_t i = 0; i < route->size(); ++i) {
                    std::cout << (i == 0 ? " " : " -> ") << "(" << (*route)[i].x << ", " << (*route)[i].y
                              << ")";
                }
                std::cout << "\n";
            }
            pathfinding::printPath(std::cout, grid, route.get());
            results.push_back({start, target, std::move(route)});
        }

        // Save the SVG and movement list as data/results/<map name>.svg / .json.
        const std::string mapName = std::filesystem::path(path).stem().string();
        const std::filesystem::path resultsDir = "data/results";
        std::filesystem::create_directories(resultsDir);
        const auto svgPath = resultsDir / (mapName + ".svg");
        const auto jsonPath = resultsDir / (mapName + ".json");

        std::ofstream svgFile(svgPath);
        pathfinding::writeSvg(svgFile, grid, results);
        std::ofstream jsonFile(jsonPath);
        pathfinding::writePathsJson(jsonFile, mapName, results);
        if (!svgFile || !jsonFile) {
            std::cerr << "error: could not write results to " << resultsDir << "\n";
            return 1;
        }
        std::cout << "\nSaved " << svgPath.string() << " and " << jsonPath.string() << "\n";
    } catch (const pathfinding::MapLoadError& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
