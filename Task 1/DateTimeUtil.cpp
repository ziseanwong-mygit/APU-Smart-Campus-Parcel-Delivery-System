// DateTimeUtil.cpp
// Purpose: implementation of the UTC ISO-8601 helpers (no <chrono>, no regex: plain character checks).
#include "DateTimeUtil.hpp"

#include <cctype>
#include <cstdio>
#include <ctime>
using namespace std;

namespace task1 {

namespace {

constexpr int MIN_YEAR = 2000;
constexpr int MAX_YEAR = 2100;
constexpr size_t ISO_LENGTH = 20;   // "YYYY-MM-DDThh:mm:ssZ"

struct IsoParts {
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;
};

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

// Checks the whole pattern and every range; fills 'p' when valid.
bool parseIso(const string& s, IsoParts& p) {
    if (s.size() != ISO_LENGTH) {
        return false;
    }
    // Fixed separators: YYYY-MM-DDThh:mm:ssZ (capital T and Z only)
    if (s[4] != '-' || s[7] != '-' || s[10] != 'T' || s[13] != ':' || s[16] != ':' || s[19] != 'Z') {
        return false;
    }
    if (!readDigits(s, 0, 4, p.year) || !readDigits(s, 5, 2, p.month) || !readDigits(s, 8, 2, p.day) ||
        !readDigits(s, 11, 2, p.hour) || !readDigits(s, 14, 2, p.minute) || !readDigits(s, 17, 2, p.second)) {
        return false;
    }
    if (p.year < MIN_YEAR || p.year > MAX_YEAR || p.month < 1 || p.month > 12) {
        return false;
    }
    if (p.day < 1 || p.day > daysInMonth(p.year, p.month)) {
        return false;
    }
    return p.hour < 24 && p.minute < 60 && p.second < 60;
}

// Thread-safe, portable UTC conversion: MSVC has gmtime_s, other compilers have gmtime_r.
bool toUtcTm(time_t t, tm& out) {
#ifdef _WIN32
    return gmtime_s(&out, &t) == 0;
#else
    return gmtime_r(&t, &out) != nullptr;
#endif
}

// Days since 1970-01-01 for a calendar date (days-from-civil algorithm, H. Hinnant).
// Idea: shift the year so it starts on 1 March (the leap day is then the LAST day of the year),
// split into 400-year "eras" of exactly 146097 days, then count days inside the era.
// Years here are always >= 2000, so no negative-year handling is needed.
long daysFromCivil(int year, int month, int day) {
    if (month <= 2) {
        year -= 1;
    }
    const long era = year / 400;
    const long yearOfEra = year - era * 400;                                   // 0..399
    const long monthShifted = month > 2 ? month - 3 : month + 9;               // March = 0 ... Feb = 11
    const long dayOfYear = (153 * monthShifted + 2) / 5 + day - 1;             // 0..365
    const long dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
    return era * 146097 + dayOfEra - 719468;                                   // 719468 = days 0000-03-01 to 1970-01-01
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

bool isValidIsoUtc(const string& iso) {
    IsoParts p;
    return parseIso(iso, p);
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

long daysBetween(const string& earlier, const string& later) {
    IsoParts a;
    IsoParts b;
    if (!parseIso(earlier, a) || !parseIso(later, b)) {
        return 0;
    }
    return daysFromCivil(b.year, b.month, b.day) - daysFromCivil(a.year, a.month, a.day);
}

}  // namespace task1
