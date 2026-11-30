#include <iostream>
#include <optional>
#include <string>

#include "pathfinding/map.h"
#include "pathfinding/pathfinding.h"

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
        for (const auto& targetIndex : grid.targetIndices()) {
            const pathfinding::Position target = toPosition(targetIndex);
            std::cout << "\nPath from (" << start.x << ", " << start.y << ") to (" << target.x << ", "
                      << target.y << ") [x, y]: ";

            const auto path = pathfinding::findPath(grid, start, target);
            if (!path) {
                std::cout << "no path\n";
                pathfinding::printPath(std::cout, grid, nullptr);
                continue;
            }
            std::cout << path->size() - 1 << " moves\n ";
            for (std::size_t i = 0; i < path->size(); ++i) {
                std::cout << (i == 0 ? " " : " -> ") << "(" << (*path)[i].x << ", " << (*path)[i].y << ")";
            }
            std::cout << "\n";
            pathfinding::printPath(std::cout, grid, path.get());
        }
    } catch (const pathfinding::MapLoadError& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
