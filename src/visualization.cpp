/**
 * @file visualization.cpp
 * @brief Text map printer, SVG writer and movement JSON writer.
 */
#include "pathfinding/visualization.h"

#include <algorithm>
#include <cstddef>
#include <sstream>

#include <nlohmann/json.hpp>

namespace pathfinding {

namespace {

/// @brief Pixels per tile in the SVG.
constexpr int kTileSize = 20;
/// @brief Margin that keeps the boundary stroke inside the image.
constexpr int kPadding = 2;
/// @brief Height of the strip above the grid for the time step label.
constexpr int kHeaderHeight = 24;
/// @brief Animation speed in time steps per second.
constexpr double kStepsPerSecond = 8.0;
/// @brief Fill of ground tiles.
constexpr const char* kGroundColor = "#ffffff";
/// @brief Fill of elevated tiles.
constexpr const char* kElevatedColor = "#2e7d32";
/// @brief Outline of every tile.
constexpr const char* kTileOutlineColor = "#d9d9d9";
/// @brief Color of the grid boundary.
constexpr const char* kBoundaryColor = "#000000";
/// @brief Color of the start, targets and paths.
constexpr const char* kRouteColor = "#1f5fd6";
/// @brief Fill of the animated units.
constexpr const char* kUnitColor = "#e8710a";

/// @brief True if `p` is inside the grid.
bool isOnGrid(const Grid& grid, Position p) {
    return p.x >= 0 && p.y >= 0 && static_cast<std::size_t>(p.x) < grid.width() &&
           static_cast<std::size_t>(p.y) < grid.height();
}

/// @brief Pixel coordinate of a tile's center along one axis.
double tileCenter(int index) {
    return index * kTileSize + kTileSize / 2.0;
}

/// @brief Converts a (row, col) grid index to an (x, y) position.
Position toPosition(GridIndex index) {
    return {static_cast<int>(index.col), static_cast<int>(index.row)};
}

/// @brief Time step at which the unit reaches its target.
int arrivalTime(const UnitPlan& plan) {
    return plan.spawnTime + static_cast<int>(plan.path.size()) - 1;
}

/// @brief Name of the step from `from` to `to`: "up", "down", "left", "right", "wait" or "invalid".
const char* directionName(Position from, Position to) {
    if (to == from) return "wait";
    if (to.x == from.x + 1 && to.y == from.y) return "right";
    if (to.x == from.x - 1 && to.y == from.y) return "left";
    if (to.y == from.y + 1 && to.x == from.x) return "down";
    if (to.y == from.y - 1 && to.x == from.x) return "up";
    return "invalid";
}

/// @brief Position as a `{"x", "y"}` JSON object.
nlohmann::ordered_json toJson(Position p) {
    return {{"x", p.x}, {"y", p.y}};
}

/// @brief Start of frame `frame` as a fraction of the animation loop.
std::string keyTime(int frame, int frameCount) {
    std::ostringstream out;
    out << static_cast<double>(frame) / frameCount;
    return out.str();
}

/// @brief Writes a discrete SMIL animation that shows an element during frames `[first, last]`.
void writeVisibilityAnimation(std::ostream& out, int first, int last, int frameCount, const std::string& dur) {
    std::string values;
    std::string keyTimes;
    if (first > 0) {
        values = "hidden;visible";
        keyTimes = "0;" + keyTime(first, frameCount);
    } else {
        values = "visible";
        keyTimes = "0";
    }
    if (last + 1 < frameCount) {
        values += ";hidden";
        keyTimes += ";" + keyTime(last + 1, frameCount);
    }
    out << "<animate attributeName=\"visibility\" values=\"" << values << "\" keyTimes=\"" << keyTimes
        << "\" dur=\"" << dur << "\" calcMode=\"discrete\" repeatCount=\"indefinite\"/>";
}

}  // namespace

void printPaths(std::ostream& out, const Grid& grid, const std::vector<UnitPlan>* plans) {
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

    if (plans) {
        for (const auto& plan : *plans) {
            for (const Position& p : plan.path) {
                if (!isOnGrid(grid, p)) continue;
                char& cell = rows[static_cast<std::size_t>(p.y)][static_cast<std::size_t>(p.x)];
                if (cell == ' ') cell = 'O';
            }
        }
    }

    const std::string border(grid.width() + 2, '-');
    out << border << '\n';
    for (const auto& row : rows) {
        out << '|' << row << "|\n";
    }
    out << border << '\n';
}

void writeSvg(std::ostream& out, const Grid& grid, const std::vector<UnitPlan>* plans, bool animate) {
    const auto gridWidth = static_cast<int>(grid.width()) * kTileSize;
    const auto gridHeight = static_cast<int>(grid.height()) * kTileSize;
    const int imageWidth = gridWidth + 2 * kPadding;
    const int headerHeight = animate ? kHeaderHeight : kPadding;  // no time label when static
    const int imageHeight = gridHeight + headerHeight + kPadding;

    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << imageWidth << "\" height=\""
        << imageHeight << "\" viewBox=\"0 0 " << imageWidth << ' ' << imageHeight << "\">\n";
    out << "<rect width=\"100%\" height=\"100%\" fill=\"#ffffff\"/>\n";
    out << "<g transform=\"translate(" << kPadding << ' ' << headerHeight << ")\">\n";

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

    // Paths.
    if (plans) {
        for (const auto& plan : *plans) {
            if (plan.path.size() < 2) continue;
            out << "<polyline fill=\"none\" stroke=\"" << kRouteColor
                << "\" stroke-width=\"3\" stroke-dasharray=\"6 4\" stroke-linecap=\"round\" "
                   "stroke-linejoin=\"round\" points=\"";
            for (std::size_t i = 0; i < plan.path.size(); ++i) {
                out << (i == 0 ? "" : " ") << tileCenter(plan.path[i].x) << ',' << tileCenter(plan.path[i].y);
            }
            out << "\"/>\n";
        }
    }

    // Start.
    const Position start = toPosition(grid.startIndex());
    out << "<circle cx=\"" << tileCenter(start.x) << "\" cy=\"" << tileCenter(start.y) << "\" r=\""
        << kTileSize * 0.35 << "\" fill=\"" << kRouteColor << "\"/>\n";

    // Targets.
    const double arm = kTileSize * 0.35;
    for (const GridIndex& index : grid.targetIndices()) {
        const Position target = toPosition(index);
        const double tx = tileCenter(target.x);
        const double ty = tileCenter(target.y);
        out << "<path d=\"M " << tx - arm << ' ' << ty - arm << " L " << tx + arm << ' ' << ty + arm
            << " M " << tx - arm << ' ' << ty + arm << " L " << tx + arm << ' ' << ty - arm
            << "\" stroke=\"" << kRouteColor << "\" stroke-width=\"3\" stroke-linecap=\"round\"/>\n";
    }

    // Animation: one frame per time step, plus an empty frame before the loop restarts.
    if (animate && plans && !plans->empty()) {
        int lastArrival = 0;
        for (const auto& plan : *plans) lastArrival = std::max(lastArrival, arrivalTime(plan));
        const int frameCount = lastArrival + 2;
        std::ostringstream durText;
        durText << frameCount / kStepsPerSecond << 's';
        const std::string dur = durText.str();

        for (const auto& plan : *plans) {
            // Position per frame; before spawning the (hidden) unit sits on its first tile.
            std::ostringstream values;
            std::string keyTimes;
            const auto addFrame = [&](Position p, int frame) {
                values << (keyTimes.empty() ? "" : ";") << tileCenter(p.x) << ' ' << tileCenter(p.y);
                keyTimes += (keyTimes.empty() ? "" : ";") + keyTime(frame, frameCount);
            };
            if (plan.spawnTime > 0) addFrame(plan.path.front(), 0);
            for (std::size_t i = 0; i < plan.path.size(); ++i) {
                addFrame(plan.path[i], plan.spawnTime + static_cast<int>(i));
            }

            out << "<g visibility=\"hidden\" transform=\"translate(" << tileCenter(plan.path.front().x) << ' '
                << tileCenter(plan.path.front().y) << ")\">";
            writeVisibilityAnimation(out, plan.spawnTime, arrivalTime(plan), frameCount, dur);
            out << "<animateTransform attributeName=\"transform\" type=\"translate\" values=\"" << values.str()
                << "\" keyTimes=\"" << keyTimes << "\" dur=\"" << dur
                << "\" calcMode=\"discrete\" repeatCount=\"indefinite\"/>";
            out << "<circle r=\"" << kTileSize * 0.4 << "\" fill=\"" << kUnitColor
                << "\" stroke=\"#ffffff\" stroke-width=\"1\"/>";
            out << "<text text-anchor=\"middle\" dominant-baseline=\"central\" font-family=\"sans-serif\" "
                   "font-size=\""
                << kTileSize * 0.45 << "\" fill=\"#ffffff\">" << plan.unit << "</text></g>\n";
        }

        // Time step label above the grid.
        for (int frame = 0; frame < frameCount; ++frame) {
            out << "<text x=\"0\" y=\"" << -kHeaderHeight / 2 << "\" dominant-baseline=\"central\" "
                << "font-family=\"sans-serif\" font-size=\"14\" visibility=\"hidden\">t = " << frame;
            writeVisibilityAnimation(out, frame, frame, frameCount, dur);
            out << "</text>\n";
        }
    }

    out << "</g>\n</svg>\n";
}

void writePathsJson(std::ostream& out, const std::string& mapName, const std::vector<UnitPlan>* plans) {
    nlohmann::ordered_json units = nullptr;
    if (plans) {
        units = nlohmann::ordered_json::array();
        for (const auto& plan : *plans) {
            nlohmann::ordered_json positions = nlohmann::ordered_json::array();
            nlohmann::ordered_json directions = nlohmann::ordered_json::array();
            int waits = 0;
            for (std::size_t i = 0; i < plan.path.size(); ++i) {
                positions.push_back(toJson(plan.path[i]));
                if (i == 0) continue;
                if (plan.path[i] == plan.path[i - 1]) ++waits;
                directions.push_back(directionName(plan.path[i - 1], plan.path[i]));
            }
            units.push_back({
                {"unit", plan.unit},
                {"target_id", plan.targetId},
                {"spawn_time", plan.spawnTime},
                {"arrival_time", arrivalTime(plan)},
                {"start", toJson(plan.path.front())},
                {"target", toJson(plan.target)},
                {"steps", directions.size()},
                {"waits", waits},
                {"path", std::move(positions)},
                {"directions", std::move(directions)},
            });
        }
    }

    out << nlohmann::ordered_json{{"map", mapName}, {"units", std::move(units)}}.dump(2) << '\n';
}

}  // namespace pathfinding
