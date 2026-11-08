// Task1MenuData.hpp
// Purpose: the two helpers every menu uses for persistence: loading at start-up and autosave.
// (There is no data menu: the parcel file is read and written automatically.)
#pragma once

#include "ParcelService.hpp"

namespace task1 {

// Loads the saved parcel file (the program's own save file) at start-up and says what happened
// (rows skipped, first warnings). A missing parcel file is normal on the first run.
void loadStartupData(ParcelService& service);

// The parcel data file in use: DATA_FILE_PATH, or the path given to setDataFilePath.
const string& dataFilePath();
void setDataFilePath(const string& path);

// Saves all parcels to the data file (dataFilePath()). The menus call it after every action that may have changed a
// parcel, and once more on exit. A failure is reported (the data then only lives in memory) but never
// stops the program. It prints nothing when the save works.
void autosave(const ParcelService& service);

}  // namespace task1
