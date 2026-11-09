// DateTimeUtil.cpp
// Purpose: implementation of the UTC ISO-8601 helpers (no <chrono>, no regex: plain character checks).
#include "DateTimeUtil.hpp"

#include <cctype>
#include <cstdio>
#include <ctime>

#include "StringUtil.hpp"
using namespace std;

namespace task1 {

namespace {

constexpr int MIN_YEAR = 2000;
constexpr int MAX_YEAR = 2100;
constexpr size_t ISO_LENGTH = 20;           // "YYYY-MM-DDThh:mm:ssZ"
constexpr size_t SHORT_INPUT_LENGTH = 16;   // "YYYY-MM-DD hh:mm"
constexpr size_t LONG_INPUT_LENGTH = 19;    // "YYYY-MM-DD hh:mm:ss"

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int daysInMonth(int year, int month) {
    static const int DAYS[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return DAYS[month - 1];   // caller guarantees 1 <= month <= 12
}

// Reads 'len' digits starting at pos into out. Returns false if any character is not a digit.
bool readDigits(const string& s, size_t pos, size_t len, int& out) {
    out = 0;
    for (size_t i = pos; i < pos + len; ++i) {
        if (isdigit(static_cast<unsigned char>(s[i])) == 0) {
            return false;
        }
        out = out * 10 + (s[i] - '0');
    }
    return true;
}

// Thread-safe, portable local-time conversion (MSVC has localtime_s, other compilers have localtime_r).
// The team files all use local time, so "now" must be local too (it is compared with arrival times).
bool toUtcTm(time_t t, tm& out) {
#ifdef _WIN32
    return localtime_s(&out, &t) == 0;
#else
    return localtime_r(&t, &out) != nullptr;
#endif
}

}  // namespace

string nowUtcIso() {
    tm parts = {};
    if (!toUtcTm(time(nullptr), parts)) {
        return "2000-01-01T00:00:00Z";   // cannot happen on a working system; keeps the result valid
    }
    char buffer[ISO_LENGTH + 1];
    snprintf(buffer, sizeof(buffer), "%04d-%02d-%02dT%02d:%02d:%02dZ",
                  parts.tm_year + 1900, parts.tm_mon + 1, parts.tm_mday,
                  parts.tm_hour, parts.tm_min, parts.tm_sec);
    return buffer;
}

bool isValidIsoUtc(const string& s) {
    if (s.size() != ISO_LENGTH) {
        return false;
    }
    // Fixed separators: YYYY-MM-DDThh:mm:ssZ (capital T and Z only)
    if (s[4] != '-' || s[7] != '-' || s[10] != 'T' || s[13] != ':' || s[16] != ':' || s[19] != 'Z') {
        return false;
    }
    int year, month, day, hour, minute, second;
    if (!readDigits(s, 0, 4, year) || !readDigits(s, 5, 2, month) || !readDigits(s, 8, 2, day) ||
        !readDigits(s, 11, 2, hour) || !readDigits(s, 14, 2, minute) || !readDigits(s, 17, 2, second)) {
        return false;
    }
    if (year < MIN_YEAR || year > MAX_YEAR || month < 1 || month > 12) {
        return false;
    }
    if (day < 1 || day > daysInMonth(year, month)) {
        return false;
    }
    return hour < 24 && minute < 60 && second < 60;
}

bool normalizeDateTimeInput(const string& in, string& isoOut) {
    const string text = trim(in);
    string candidate = text;
    if (text.size() == SHORT_INPUT_LENGTH && text[10] == ' ') {          // "YYYY-MM-DD hh:mm"
        candidate = text.substr(0, 10) + "T" + text.substr(11) + ":00Z";
    } else if (text.size() == LONG_INPUT_LENGTH && text[10] == ' ') {    // "YYYY-MM-DD hh:mm:ss"
        candidate = text.substr(0, 10) + "T" + text.substr(11) + "Z";
    }
    // Anything else is tested as-is, so only the canonical form can pass. isValidIsoUtc checks every
    // character, so a bad separator or a missing leading zero (e.g. "9:15") is still rejected.
    if (!isValidIsoUtc(candidate)) {
        return false;
    }
    isoOut = candidate;
    return true;
}

int compareIso(const string& a, const string& b) {
    // Every valid timestamp has the same fixed width and the most significant unit comes first
    // (year, month, day, hour ...), with zero padding, so comparing the TEXT character by character
    // gives the same answer as comparing the points in time. No need to convert to numbers.
    const int c = a.compare(b);
    return c < 0 ? -1 : (c > 0 ? 1 : 0);
}

bool isFuture(const string& iso) {
    if (!isValidIsoUtc(iso)) {
        return false;
    }
    return compareIso(iso, nowUtcIso()) > 0;
}

}  // namespace task1
