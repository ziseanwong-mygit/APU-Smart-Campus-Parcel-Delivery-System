// DateTimeUtil.hpp
// Purpose: UTC ISO-8601 date/time helpers. All timestamps in Task 1 are text "YYYY-MM-DDThh:mm:ssZ".
// Pure functions (no console output).
#pragma once

#include <string>
using namespace std;

namespace task1 {

// Current UTC time as "YYYY-MM-DDThh:mm:ssZ".
string nowUtcIso();

// True when the text matches the exact pattern YYYY-MM-DDThh:mm:ssZ and is a real date/time:
// year 2000-2100, month 1-12, day valid for that month (leap years handled), hour < 24, minute/second < 60.
bool isValidIsoUtc(const string& iso);

// Accepts a date/time typed by staff or read from the team workbook and converts it to the canonical form.
// Accepted: YYYY-MM-DDThh:mm:ssZ, "YYYY-MM-DD hh:mm" and "YYYY-MM-DD hh:mm:ss". Surrounding spaces are ignored.
// Assumption: space-separated values are UTC (no time-zone conversion), so seconds default to 00 and Z is added.
// Params: in - the text; isoOut - receives the canonical timestamp (unchanged on failure).
// Returns: true if the result is a real date/time (checked with isValidIsoUtc).
bool normalizeDateTimeInput(const string& in, string& isoOut);

// Compares two valid timestamps. Returns -1 if a is earlier, 0 if equal, 1 if a is later.
int compareIso(const string& a, const string& b);

// True when the (valid) timestamp is later than the current UTC time. Invalid text returns false.
bool isFuture(const string& iso);

}  // namespace task1
