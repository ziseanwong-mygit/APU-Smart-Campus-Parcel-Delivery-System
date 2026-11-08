// ParcelStorage.hpp
// Purpose: reading and writing the native parcel CSV file (DESIGN.md section 9). No console output:
// problems are returned to the caller (an OpResult, or numbered warnings in a LoadReport).
// The storage code knows nothing about ParcelService. Loading hands every valid row to a CALLBACK
// (a plain function pointer plus a context pointer); the callback decides whether the parcel is accepted
// (duplicate ID, unknown recipient ...). I chose a function pointer instead of an abstract class because
// it is one line to declare and needs no inheritance to explain.
#pragma once

#include <string>

#include "Parcel.hpp"
#include "Result.hpp"
using namespace std;

namespace task1 {

// Number of warning texts a LoadReport keeps; further warnings are only counted.
constexpr int MAX_STORED_WARNINGS = 20;

// What happened while loading a file. Vectors are banned, so the warnings live in a fixed array.
struct LoadReport {
    bool fileFound = false;  // true once the file could be opened (a missing file is not an error for the native loader)
    int rowsRead = 0;        // data rows looked at (blank lines, the header and title rows are not counted)
    int loaded = 0;          // rows accepted by the callback
    int skipped = 0;         // rows rejected (by the file parser or by the callback)
    string warnings[MAX_STORED_WARNINGS];   // the first warnings, "line N: reason"
    int warningCount = 0;    // how many of `warnings` are filled in
    int moreWarnings = 0;    // warnings that did not fit

    // Records "line N: text". O(1)
    void addWarning(int lineNumber, const string& text);

    // Counts one data row as loaded or skipped and keeps its message (if any) as a warning. O(1)
    void recordRow(int lineNumber, bool accepted, const string& message);
};

// Decides whether a parsed parcel is accepted. Returns true to accept. `message` is filled in either way:
// the reason when it returns false (the row is skipped and the reason becomes a warning), or an optional
// non-fatal note when it returns true (for example "route repaired"), or left empty.
typedef bool (*ParcelCallback)(const Parcel& parcel, void* context, string& message);

// Writes the parcels to `path`: first to `path + ".tmp"`, then the real file is replaced. The original is
// only removed after the temporary file was written and closed successfully, so a failed write never
// damages the old file. The tiny window between remove and rename is the cost of doing it with plain
// <cstdio> (rename cannot overwrite an existing file on Windows). Header row as DESIGN section 9; commas,
// quotes and control characters never reach the file. O(n)
OpResult saveParcels(const string& path, const ParcelList& parcels);

// Reads the native CSV file. A missing file is "no data yet": success, 0 rows, and a message saying so.
// Blank lines are ignored; the header row (first field "parcelId") is skipped; a row that is wrong in any
// way (column count, unknown token, invalid ID or date, ...) is skipped with a "line N: reason" warning.
// Every valid row goes to onParcel. Returns fail only when the file exists but cannot be read. O(n)
OpResult loadParcels(const string& path, ParcelCallback onParcel, void* context, LoadReport& report);

}  // namespace task1
