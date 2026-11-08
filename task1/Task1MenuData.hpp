// Task1MenuData.hpp
// Purpose: menu 6 "Data & tools" (save, reload, sample data, workbook import, recipient directory) plus
// the two helpers every other menu uses for persistence: loading at start-up and autosave.
#pragma once

#include "ParcelService.hpp"

namespace task1 {

// Loads the recipient directory and then the saved parcel file at start-up and says what happened
// (rows skipped, first warnings). A missing parcel file is normal on the first run.
void loadStartupData(ParcelService& service);

// The parcel data file in use: DATA_FILE_PATH, or the path given to setDataFilePath.
const string& dataFilePath();
void setDataFilePath(const string& path);

// Saves all parcels to the data file (dataFilePath()). The menus call it after every action that may have changed a
// parcel, and once more on exit. A failure is reported (the data then only lives in memory) but never
// stops the program. It prints nothing when the save works.
void autosave(const ParcelService& service);

// The "Data & tools" submenu; returns when staff choose 0 (back) or the input ends.
void runDataMenu(ParcelService& service);

}  // namespace task1
