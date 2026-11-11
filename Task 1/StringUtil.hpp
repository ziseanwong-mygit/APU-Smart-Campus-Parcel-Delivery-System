// StringUtil.hpp - small pure text helpers (trim, case, number parsing, CSV splitting, table padding); all <cctype>-safe.
#pragma once

#include <cstddef>
#include <string>
using namespace std;

namespace task1 {

// Removes leading and trailing whitespace (space, tab, CR, LF ...). Returns the trimmed copy.
string trim(const string& s);

// Trims the ends and turns every run of whitespace inside the text into one space.
string collapseSpaces(const string& s);

// Returns an upper-case / lower-case copy (ASCII letters only).
string toUpper(const string& s);
string toLower(const string& s);

// True when a and b are equal ignoring ASCII letter case.
bool equalsIgnoreCase(const string& a, const string& b);

// True when needle occurs inside haystack ignoring case. An empty needle always matches.
bool containsIgnoreCase(const string& haystack, const string& needle);

// True when the text is empty or only whitespace.
bool isBlank(const string& s);

// Parses a whole number ('-' then digits only, no spaces). out is unchanged on failure; false for empty text, non-digits
// or a value outside the int range (no exceptions).
bool parseInt(const string& s, int& out);

// Splits a CSV line at every comma (our fields never contain commas). Returns the TRUE number of pieces, so a wrong
// column count is detected even beyond maxFields. Pieces are not trimmed.
int splitOnComma(const string& line, string fields[], int maxFields);

// True when the text contains ',' or '"' or a control character (these would break the CSV file).
bool hasForbiddenChars(const string& s);

// Pads with spaces on the right up to width (longer text is returned unchanged). For table columns.
string padRight(const string& s, size_t width);

// Cuts text longer than width and ends it with "..." (plain cut when width <= 3). For table columns.
string truncate(const string& s, size_t width);

}  // namespace task1
