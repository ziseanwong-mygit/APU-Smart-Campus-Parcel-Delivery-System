// Task1Api.hpp
// Purpose: the only public entry point of the Task 1 module (used by the team's integration main).
#pragma once

#include <string>

namespace task1 {

// Runs the interactive Task 1 menu (loads the saved data first, saves on exit). Returns: 0 on normal exit.
int runTask1Module();

// Uses `path` instead of the default data/task1_parcels.csv for loading and saving. Call it BEFORE
// runTask1Module (main.cpp does this for the command-line option --data <path>).
void setDataFilePath(const std::string& path);

}  // namespace task1
