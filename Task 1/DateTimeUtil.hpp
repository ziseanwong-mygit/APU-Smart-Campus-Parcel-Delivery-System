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

// Compares two valid timestamps. Returns -1 if a is earlier, 0 if equal, 1 if a is later.
int compareIso(const string& a, const string& b);

// True when the (valid) timestamp is later than the current UTC time. Invalid text returns false.
bool isFuture(const string& iso);

// Whole calendar days from the date of 'earlier' to the date of 'later' (negative if later is before earlier).
// Time of day is ignored. Returns 0 if either text is not a valid timestamp.
long daysBetween(const string& earlier, const string& later);

}  // namespace task1
