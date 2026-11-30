#pragma once

#include <ostream>
#include <string>
#include <vector>

#include "pathfinding/map.h"
#include "pathfinding/pathfinding.h"

namespace pathfinding {

// Prints the grid with every unit's path drawn on it, surrounded by a '-' / '|' border:
//   ' ' ground, 'X' elevated, 'S' start, 'T' target, 'O' path.
// Start and target tiles keep their letters. Pass nullptr for plans to print the grid alone.
void printPaths(std::ostream& out, const Grid& grid, const std::vector<UnitPlan>* plans);

// Writes an SVG of the plan: white ground tiles, green elevated tiles, a black boundary, a
// blue circle at the start, a blue X on each target, and a blue dashed line along each unit's
// path. When `animate` is true it also adds a looping animation at 8 time steps per second:
// each unit is a numbered orange circle that appears at the start on its spawn step, moves
// one step at a time, and disappears after reaching its target; a "t = k" label shows the
// current step. Pass nullptr for plans to draw the grid alone.
void writeSvg(std::ostream& out, const Grid& grid, const std::vector<UnitPlan>* plans, bool animate = true);

// Writes the plan as JSON: for each unit, its target id, spawn and arrival times, start,
// target, step and wait counts, positions per time step, and step directions
// ("up", "down", "left", "right", "wait"). "units" is null when plans is nullptr.
void writePathsJson(std::ostream& out, const std::string& mapName, const std::vector<UnitPlan>* plans);

}  // namespace pathfinding
