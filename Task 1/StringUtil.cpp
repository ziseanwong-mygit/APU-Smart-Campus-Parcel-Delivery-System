// StringUtil.cpp
// Purpose: implementation of the text helpers declared in StringUtil.hpp.
#include "StringUtil.hpp"

#include <cctype>
#include <climits>
using namespace std;

namespace task1 {

namespace {

// <cctype> functions have undefined behaviour for negative char values, so always go through these.
bool isSpaceChar(char c) { 
    return isspace(static_cast<unsigned char>(c)) != 0; 
}
bool isDigitChar(char c) { 
    return isdigit(static_cast<unsigned char>(c)) != 0; 
}

}  // namespace

string trim(const string& s) {
    size_t first = 0;
    while (first < s.size() && isSpaceChar(s[first])) {
        ++first;
    }
    size_t last = s.size();
    while (last > first && isSpaceChar(s[last - 1])) {
        --last;
    }
    return s.substr(first, last - first);
}

string collapseSpaces(const string& s) {
    string result;
    bool pendingSpace = false;   // a whitespace run was seen; emit one space before the next word
    for (size_t i = 0; i < s.size(); ++i) {
        if (isSpaceChar(s[i])) {
            pendingSpace = !result.empty();   // leading whitespace is dropped
            continue;
        }
        if (pendingSpace) {
            result += ' ';
            pendingSpace = false;
        }
        result += s[i];
    }
    return result;
}

string toUpper(const string& s) {
    string result = s;
    for (size_t i = 0; i < result.size(); ++i) {
        result[i] = static_cast<char>(toupper(static_cast<unsigned char>(result[i])));
    }
    return result;
}

string toLower(const string& s) {
    string result = s;
    for (size_t i = 0; i < result.size(); ++i) {
        result[i] = static_cast<char>(tolower(static_cast<unsigned char>(result[i])));
    }
    return result;
}

bool equalsIgnoreCase(const string& a, const string& b) {
    return a.size() == b.size() && toLower(a) == toLower(b);
}

bool containsIgnoreCase(const string& haystack, const string& needle) {
    return toLower(haystack).find(toLower(needle)) != string::npos;
}

bool isBlank(const string& s) {
    return trim(s).empty();
}

bool parseInt(const string& s, int& out) {
    size_t pos = 0;
    bool negative = false;
    if (!s.empty() && s[0] == '-') {
        negative = true;
        pos = 1;
    }
    if (pos >= s.size()) {
        return false;   // empty text or just "-"
    }
    // Accumulate in long long and stop as soon as the value is too big for an int,
    // so the long long itself can never overflow.
    long long value = 0;
    const long long limit = static_cast<long long>(INT_MAX) + 1;   // |INT_MIN|
    for (; pos < s.size(); ++pos) {
        if (!isDigitChar(s[pos])) {
            return false;
        }
        value = value * 10 + (s[pos] - '0');
        if (value > limit) {
            return false;
        }
    }
    if (negative) {
        value = -value;
    }
    if (value < INT_MIN || value > INT_MAX) {
        return false;   // 2147483648 (positive) is the only value that gets here out of range
    }
    out = static_cast<int>(value);
    return true;
}

int splitOnComma(const string& line, string fields[], int maxFields) {
    int count = 0;
    size_t start = 0;
    while (true) {
        const size_t comma = line.find(',', start);
        const string piece = line.substr(start, comma == string::npos ? string::npos : comma - start);
        if (count < maxFields) {
            fields[count] = piece;
        }
        ++count;
        if (comma == string::npos) {
            return count;
        }
        start = comma + 1;
    }
}

bool hasForbiddenChars(const string& s) {
    for (size_t i = 0; i < s.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c == ',' || c == '"' || iscntrl(c) != 0) {
            return true;
        }
    }
    return false;
}

string padRight(const string& s, size_t width) {
    if (s.size() >= width) {
        return s;
    }
    return s + string(width - s.size(), ' ');
}

string truncate(const string& s, size_t width) {
    if (s.size() <= width) {
        return s;
    }
    if (width <= 3) {
        return s.substr(0, width);
    }
    return s.substr(0, width - 3) + "...";
}

}  // namespace task1
