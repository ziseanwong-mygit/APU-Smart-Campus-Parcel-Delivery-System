// Task1Api.hpp
// Purpose: the only public entry point of the Task 1 module (used by the team's integration main).
#pragma once

#include <string>

#include "ParcelService.hpp"

namespace task1 {

// The one ParcelService of the whole program. Task 1 owns the parcel records, so the menu and the other
// modules (Task 2 ...) all work on this same object.
ParcelService& sharedParcelService();

// Loads the parcel file (Parcels.csv) into the shared service, replacing what it holds. A missing file is
// success with no parcels.
OpResult loadSharedParcels();

// Saves the shared service to the parcel file. Prints only when the save fails.
void saveSharedParcels();

// Runs the interactive Task 1 menu (loads the saved data first, saves on exit). Returns: 0 on normal exit.
int runTask1Module();

// Uses `path` instead of the default Parcels.csv for loading and saving. Call it BEFORE
// runTask1Module (main.cpp does this for the command-line option --data <path>).
void setDataFilePath(const std::string& path);

}  // namespace task1
