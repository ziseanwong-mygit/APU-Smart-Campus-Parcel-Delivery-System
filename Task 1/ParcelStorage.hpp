// ParcelStorage.hpp - reading and writing the parcel CSV file (DESIGN.md section 9). No console output: problems are
// returned (an OpResult, or numbered warnings in a LoadReport). Loading hands every valid row to a CALLBACK (a function
// pointer plus a context pointer) that decides whether the parcel is accepted; storage knows nothing about ParcelService.
#pragma once

#include <string>

#include "Parcel.hpp"
#include "Result.hpp"
using namespace std;

namespace task1 {

// Number of warning texts a LoadReport keeps; further ones are only counted.
constexpr int MAX_STORED_WARNINGS = 20;

// What happened while loading a file. The warnings live in a fixed array (vectors are banned).
struct LoadReport {
    bool fileFound = false;
    int rowsRead = 0;
    int loaded = 0;
    int skipped = 0;
    string warnings[MAX_STORED_WARNINGS];
    int warningCount = 0;
    int moreWarnings = 0;

    // Records "line N: text". O(1)
    void addWarning(int lineNumber, const string& text);

    // Counts one data row as loaded or skipped and keeps its message (if any) as a warning. O(1)
    void recordRow(int lineNumber, bool accepted, const string& message);
};

// Decides whether a parsed parcel is accepted. `message` is the reason when it returns false (the row is skipped),
// or an optional note when it returns true.
typedef bool (*ParcelCallback)(const Parcel& parcel, void* context, string& message);

// Writes the parcels to `path`: to `path + ".tmp"` first, then the real file is replaced, so a failed write never
// damages the old file. Commas, quotes and control characters never reach the file. O(n)
OpResult saveParcels(const string& path, const ParcelList& parcels);

// Reads the CSV. A missing file is "no data yet" (success, 0 rows). The header and blank lines are ignored; a bad row is
// skipped with a "line N: reason" warning; every valid row goes to onParcel. O(n)
OpResult loadParcels(const string& path, ParcelCallback onParcel, void* context, LoadReport& report);

}  // namespace task1
