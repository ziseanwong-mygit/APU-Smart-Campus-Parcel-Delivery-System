// Task1Api.hpp
// Purpose: the only public entry point of the Task 1 module (used by the team's integration main).
// Other modules are NOT required to call anything here except runTask1Module(); the query functions
// exist as a stable seam for the integrator and for the Task 1 demo. They never change any data.
// The queries read the same data file as the menu (data/task1_parcels.csv), loaded on first use.
// Task 1's own Parcel class is exposed by value only (copyAllParcels / getParcelCopy); the integrator
// converts it to another module's class (docs/TASK1_DATA_FORMAT.md).
#pragma once

#include <string>

#include "Parcel.hpp"

namespace task1 {

// Runs the interactive Task 1 menu (loads the saved data first, saves on exit). Returns: 0 on normal exit.
int runTask1Module();

// Uses `path` instead of the default data/task1_parcels.csv for loading and saving. Call it BEFORE
// runTask1Module or any query (main.cpp does this for the command-line option --data <path>).
void setDataFilePath(const std::string& path);

// True if a parcel with this ID is registered (ID compared ignoring case and surrounding spaces).
bool parcelExists(const std::string& id);

// Fills outStatus with the status text (e.g. "Ready for Collection"). Returns false if there is no such parcel.
bool getParcelStatus(const std::string& id, std::string& outStatus);

// Fills outLine with one line: "P1001 | Alicia Tan (REC001) | Standard Parcel | Pending | Collection".
// Returns false if there is no such parcel.
bool getParcelSummary(const std::string& id, std::string& outLine);

// Copies every parcel by value into a new[] array (caller delete[]s it). Returns the count; with no
// parcels returns 0 and outArray = nullptr. The order is by arrival time, oldest first.
int copyAllParcels(Parcel*& outArray);

// Copies one parcel into `out`. Returns false (out unchanged) if there is no such parcel.
bool getParcelCopy(const std::string& id, Parcel& out);

}  // namespace task1
