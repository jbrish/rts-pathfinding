/**
 * @file visualization.h
 * @brief Text, SVG and JSON output for a multi-unit plan.
 */
#pragma once

#include <ostream>
#include <string>
#include <vector>

#include "pathfinding/map.h"
#include "pathfinding/pathfinding.h"

namespace pathfinding {

/**
 * @brief Prints the grid with every unit's path drawn on it.
 *
 * Symbols: ' ' ground, 'X' elevated, 'S' start, 'T' target, 'O' path. Start and target tiles
 * keep their letters. The grid is surrounded by a '-' / '|' border.
 *
 * @param out Stream to print to.
 * @param grid The map.
 * @param plans Units to draw, or `nullptr` to print the grid alone.
 */
void printPaths(std::ostream& out, const Grid& grid, const std::vector<UnitPlan>* plans);

/**
 * @brief Writes an SVG image of the grid and plan.
 *
 * Static layer: white ground tiles, green elevated tiles, a black boundary, a blue circle at
 * the start, a blue X on each target, and a blue dashed line along each unit's path.
 *
 * When `animate` is true it also adds a looping SMIL animation at 8 time steps per second.
 * Each unit is a numbered orange circle that appears at the start on its spawn step, moves
 * one step at a time, and disappears after reaching its target. A "t = k" label shows the
 * current step.
 *
 * @param out Stream to write the SVG document to.
 * @param grid The map.
 * @param plans Units to draw, or `nullptr` to draw the grid alone.
 * @param animate Whether to add the unit animation and time label.
 */
void writeSvg(std::ostream& out, const Grid& grid, const std::vector<UnitPlan>* plans, bool animate = true);

/**
 * @brief Writes the plan as JSON.
 *
 * Output: `{"map": mapName, "units": [...]}`. Each unit entry has `unit`, `target_id`,
 * `spawn_time`, `arrival_time`, `start`, `target`, `steps`, `waits`, `path` (one `{x, y}` per
 * time step) and `directions` ("up", "down", "left", "right" or "wait").
 *
 * @param out Stream to write the JSON document to.
 * @param mapName Name stored in the `map` field.
 * @param plans Units to write; `units` is `null` when this is `nullptr`.
 */
void writePathsJson(std::ostream& out, const std::string& mapName, const std::vector<UnitPlan>* plans);

}  // namespace pathfinding
