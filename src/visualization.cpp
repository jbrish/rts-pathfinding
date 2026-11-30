#include "pathfinding/visualization.h"

#include <cstddef>

#include <nlohmann/json.hpp>

namespace pathfinding {

namespace {

// SVG layout and colors.
constexpr int kTileSize = 20;          // pixels per tile
constexpr int kPadding = 2;            // keeps the boundary stroke inside the image
constexpr const char* kGroundColor = "#ffffff";
constexpr const char* kElevatedColor = "#2e7d32";
constexpr const char* kTileOutlineColor = "#d9d9d9";
constexpr const char* kBoundaryColor = "#000000";
constexpr const char* kRouteColor = "#1f5fd6";  // start, target, and path

bool isOnGrid(const Grid& grid, Position p) {
    return p.x >= 0 && p.y >= 0 && static_cast<std::size_t>(p.x) < grid.width() &&
           static_cast<std::size_t>(p.y) < grid.height();
}

// Pixel coordinate of a tile's center along one axis.
double tileCenter(int index) {
    return index * kTileSize + kTileSize / 2.0;
}

const char* directionName(Position from, Position to) {
    if (to.x == from.x + 1 && to.y == from.y) return "right";
    if (to.x == from.x - 1 && to.y == from.y) return "left";
    if (to.y == from.y + 1 && to.x == from.x) return "down";
    if (to.y == from.y - 1 && to.x == from.x) return "up";
    return "invalid";
}

nlohmann::ordered_json toJson(Position p) {
    return {{"x", p.x}, {"y", p.y}};
}

}  // namespace

void printPath(std::ostream& out, const Grid& grid, const std::vector<Position>* path) {
    std::vector<std::string> rows(grid.height(), std::string(grid.width(), ' '));
    for (std::size_t row = 0; row < grid.height(); ++row) {
        for (std::size_t col = 0; col < grid.width(); ++col) {
            switch (grid.at(row, col)) {
                case TileType::Ground: rows[row][col] = ' '; break;
                case TileType::Elevated: rows[row][col] = 'X'; break;
                case TileType::Start: rows[row][col] = 'S'; break;
                case TileType::Target: rows[row][col] = 'T'; break;
            }
        }
    }

    if (path) {
        for (const Position& p : *path) {
            if (!isOnGrid(grid, p)) continue;
            char& cell = rows[static_cast<std::size_t>(p.y)][static_cast<std::size_t>(p.x)];
            if (cell == ' ') cell = 'O';
        }
    }

    const std::string border(grid.width() + 2, '-');
    out << border << '\n';
    for (const auto& row : rows) {
        out << '|' << row << "|\n";
    }
    out << border << '\n';
}

void writeSvg(std::ostream& out, const Grid& grid, const std::vector<PathResult>& results) {
    const auto gridWidth = static_cast<int>(grid.width()) * kTileSize;
    const auto gridHeight = static_cast<int>(grid.height()) * kTileSize;
    const int imageWidth = gridWidth + 2 * kPadding;
    const int imageHeight = gridHeight + 2 * kPadding;

    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << imageWidth << "\" height=\""
        << imageHeight << "\" viewBox=\"0 0 " << imageWidth << ' ' << imageHeight << "\">\n";
    out << "<g transform=\"translate(" << kPadding << ' ' << kPadding << ")\">\n";

    // Tiles.
    for (std::size_t row = 0; row < grid.height(); ++row) {
        for (std::size_t col = 0; col < grid.width(); ++col) {
            const char* fill = grid.at(row, col) == TileType::Elevated ? kElevatedColor : kGroundColor;
            out << "<rect x=\"" << col * kTileSize << "\" y=\"" << row * kTileSize << "\" width=\""
                << kTileSize << "\" height=\"" << kTileSize << "\" fill=\"" << fill << "\" stroke=\""
                << kTileOutlineColor << "\" stroke-width=\"0.5\"/>\n";
        }
    }

    // Boundary.
    out << "<rect x=\"0\" y=\"0\" width=\"" << gridWidth << "\" height=\"" << gridHeight
        << "\" fill=\"none\" stroke=\"" << kBoundaryColor << "\" stroke-width=\"2\"/>\n";

    for (const auto& result : results) {
        // Path.
        if (result.path && result.path->size() > 1) {
            out << "<polyline fill=\"none\" stroke=\"" << kRouteColor
                << "\" stroke-width=\"3\" stroke-dasharray=\"6 4\" stroke-linecap=\"round\" "
                   "stroke-linejoin=\"round\" points=\"";
            for (std::size_t i = 0; i < result.path->size(); ++i) {
                const Position& p = (*result.path)[i];
                out << (i == 0 ? "" : " ") << tileCenter(p.x) << ',' << tileCenter(p.y);
            }
            out << "\"/>\n";
        }

        // Start.
        out << "<circle cx=\"" << tileCenter(result.start.x) << "\" cy=\"" << tileCenter(result.start.y)
            << "\" r=\"" << kTileSize * 0.35 << "\" fill=\"" << kRouteColor << "\"/>\n";

        // Target.
        const double arm = kTileSize * 0.35;
        const double tx = tileCenter(result.target.x);
        const double ty = tileCenter(result.target.y);
        out << "<path d=\"M " << tx - arm << ' ' << ty - arm << " L " << tx + arm << ' ' << ty + arm
            << " M " << tx - arm << ' ' << ty + arm << " L " << tx + arm << ' ' << ty - arm
            << "\" stroke=\"" << kRouteColor << "\" stroke-width=\"3\" stroke-linecap=\"round\"/>\n";
    }

    out << "</g>\n</svg>\n";
}

void writePathsJson(std::ostream& out, const std::string& mapName, const std::vector<PathResult>& results) {
    nlohmann::ordered_json paths = nlohmann::ordered_json::array();
    for (const auto& result : results) {
        nlohmann::ordered_json entry = {
            {"start", toJson(result.start)},
            {"target", toJson(result.target)},
            {"moves", nullptr},
            {"path", nullptr},
            {"directions", nullptr},
        };
        if (result.path) {
            nlohmann::ordered_json positions = nlohmann::ordered_json::array();
            nlohmann::ordered_json directions = nlohmann::ordered_json::array();
            for (std::size_t i = 0; i < result.path->size(); ++i) {
                positions.push_back(toJson((*result.path)[i]));
                if (i > 0) directions.push_back(directionName((*result.path)[i - 1], (*result.path)[i]));
            }
            entry["moves"] = directions.size();
            entry["path"] = std::move(positions);
            entry["directions"] = std::move(directions);
        }
        paths.push_back(std::move(entry));
    }

    out << nlohmann::ordered_json{{"map", mapName}, {"paths", std::move(paths)}}.dump(2) << '\n';
}

}  // namespace pathfinding
