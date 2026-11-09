// DateTimeUtil.hpp - UTC ISO-8601 helpers; every timestamp in Task 1 is text "YYYY-MM-DDThh:mm:ssZ". Pure functions.
#pragma once

#include <string>
using namespace std;

namespace task1 {

// Current UTC time as "YYYY-MM-DDThh:mm:ssZ".
string nowUtcIso();

// True when the text is exactly YYYY-MM-DDThh:mm:ssZ and a real date/time (leap years handled).
bool isValidIsoUtc(const string& iso);

// Converts a date/time typed by staff (or read from a file) to the canonical form. Accepts YYYY-MM-DDThh:mm:ssZ,
// "YYYY-MM-DD hh:mm" and "YYYY-MM-DD hh:mm:ss" (space forms are treated as UTC). isoOut is unchanged on failure.
bool normalizeDateTimeInput(const string& in, string& isoOut);

// Compares two valid timestamps. Returns -1 if a is earlier, 0 if equal, 1 if a is later.
int compareIso(const string& a, const string& b);

// True when the (valid) timestamp is later than the current UTC time. Invalid text returns false.
bool isFuture(const string& iso);

}  // namespace task1
