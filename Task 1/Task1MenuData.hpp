// Task1MenuData.hpp - persistence helpers every menu uses: loading at start-up and autosave (the file is read and written automatically).
#pragma once

#include "ParcelService.hpp"

namespace task1 {

// Loads the saved parcel file at start-up and says what happened (a missing file is normal on the first run).
void loadStartupData(ParcelService& service);

// The parcel data file in use: DATA_FILE_PATH, or the path given to setDataFilePath.
const string& dataFilePath();
void setDataFilePath(const string& path);

// Saves all parcels to the data file after every action that may change a parcel, and on exit. A failure is reported but never stops the program.
void autosave(const ParcelService& service);

}  // namespace task1
