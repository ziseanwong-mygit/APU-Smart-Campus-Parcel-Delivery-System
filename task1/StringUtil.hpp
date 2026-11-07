// StringUtil.hpp
// Purpose: small pure text helpers (trim, case, number parsing, table padding).
// All functions are <cctype>-safe: characters are cast to unsigned char before use.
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

// Parses a whole-number string: optional leading '-', then digits only, no spaces.
// Params: s - text; out - receives the value (unchanged on failure).
// Returns: false for empty text, non-digits, or a value outside the int range (no exceptions).
bool parseInt(const string& s, int& out);

// Splits a CSV line at every comma (plain splitting: no quote handling, our fields never contain commas).
// Params: line - the text; fields - receives the first maxFields pieces; maxFields - size of that array.
// Returns: the TRUE number of pieces (an empty line gives 1 empty piece), so a caller can detect a wrong
// column count even when it is larger than maxFields. Pieces are not trimmed.
int splitOnComma(const string& line, string fields[], int maxFields);

// True when the text contains ',' or '"' or a control character (these would break the CSV file).
bool hasForbiddenChars(const string& s);

// Pads with spaces on the right up to width (longer text is returned unchanged). For table columns.
string padRight(const string& s, size_t width);

// Cuts text longer than width and ends it with "..." (plain cut when width <= 3). For table columns.
string truncate(const string& s, size_t width);

}  // namespace task1
