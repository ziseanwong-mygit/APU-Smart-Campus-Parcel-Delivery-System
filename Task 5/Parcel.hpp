#ifndef PARCEL_HPP
#define PARCEL_HPP

#include <cstdio>
#include <ctime>
#include <string>
using namespace std;

// ---------------------------------------------------------------------------
// Shared parcel record and field validators (agreed team formats).
//   Parcel ID  : P000000AA          Recipient ID : R000000
//   Date/Time  : ISO 8601 YYYY-MM-DDThh:mm:ssZ
// Parcel Category is the same field as Parcel Type.
//
// The field rules below follow Task 1 (Parcel Intake), because parcels are registered there first
// and Task 5 must accept everything Task 1 accepts (and nothing Task 1 would reject):
//   Recipient Name   : 2-50 chars, letters, space and  ' - . / @
//   Delivery Company : 2-30 chars, letters, digits, space and  & - .
//   Arrival Date/Time: real UTC time, years 2000-2100, not in the future
// ---------------------------------------------------------------------------

const string NO_SERVICE = "None";   // Service Type before a request exists

const int PARCEL_TYPE_COUNT = 5;
const char* const PARCEL_TYPES[PARCEL_TYPE_COUNT] = {
    "Standard Parcel", "Large Parcel", "Fragile Parcel",
    "Document", "Special-Handling Parcel"
};

// "On Hold" is the extra status Task 1 added for parcels held for investigation.
const int STATUS_COUNT = 10;
const char* const PARCEL_STATUSES[STATUS_COUNT] = {
    "Received", "Pending", "Processing", "Ready for Collection",
    "Out for Delivery", "Collected", "Returned", "Missing", "Cancelled", "On Hold"
};

const int SERVICE_COUNT = 5;
const char* const SERVICE_TYPES[SERVICE_COUNT] = {
    "Recipient Collection", "Campus Delivery", "Special Handling",
    "Return to Sender", "Re-delivery"
};

struct Parcel {
    string parcelID;         // BST key
    string recipientID;
    string recipientName;
    string deliveryCompany;
    string parcelType;       // also the Parcel Category
    string serviceType;      // NO_SERVICE until a service request exists
    string arrivalDateTime;
    string status;
};

// ---- character helpers (avoid <cctype> sign issues) ----
inline bool isDigitChar(char c) { return c >= '0' && c <= '9'; }
inline bool isUpperChar(char c) { return c >= 'A' && c <= 'Z'; }
inline bool isLetterChar(char c) { return isUpperChar(c) || (c >= 'a' && c <= 'z'); }

inline bool inList(const string& value, const char* const list[], int n) {
    for (int i = 0; i < n; i++)
        if (value == list[i]) return true;
    return false;
}

// ---- field validators ----
inline bool isValidParcelID(const string& id) {
    if (id.size() != 9 || id[0] != 'P') return false;
    for (int i = 1; i <= 6; i++) if (!isDigitChar(id[i])) return false;
    return isUpperChar(id[7]) && isUpperChar(id[8]);
}

inline bool isValidRecipientID(const string& id) {
    if (id.size() != 7 || id[0] != 'R') return false;
    for (int i = 1; i < 7; i++) if (!isDigitChar(id[i])) return false;
    return true;
}

// Same length limits as Task 1 (Config.hpp): name 2-50, company 2-30.
const size_t MIN_NAME_LENGTH = 2, MAX_NAME_LENGTH = 50;
const size_t MIN_COMPANY_LENGTH = 2, MAX_COMPANY_LENGTH = 30;
const int MIN_ARRIVAL_YEAR = 2000, MAX_ARRIVAL_YEAR = 2100;

// Letters, space and  ' - . / @   (Task 1 name rule)
inline bool isValidName(const string& name) {
    if (name.size() < MIN_NAME_LENGTH || name.size() > MAX_NAME_LENGTH) return false;
    if (name[0] == ' ' || name[name.size() - 1] == ' ') return false;
    for (size_t i = 0; i < name.size(); i++) {
        char c = name[i];
        if (!isLetterChar(c) && c != ' ' && c != '-' && c != '.' && c != '\'' && c != '/' && c != '@')
            return false;
    }
    return true;
}

// Letters, digits, space and  & - .   (Task 1 company rule)
inline bool isValidCompany(const string& company) {
    if (company.size() < MIN_COMPANY_LENGTH || company.size() > MAX_COMPANY_LENGTH) return false;
    if (company[0] == ' ' || company[company.size() - 1] == ' ') return false;
    for (size_t i = 0; i < company.size(); i++) {
        char c = company[i];
        if (!isLetterChar(c) && !isDigitChar(c) && c != ' ' && c != '-' && c != '&' && c != '.')
            return false;
    }
    return true;
}

inline bool isValidParcelType(const string& t) { return inList(t, PARCEL_TYPES, PARCEL_TYPE_COUNT); }
inline bool isValidStatus(const string& s)     { return inList(s, PARCEL_STATUSES, STATUS_COUNT); }
inline bool isValidServiceType(const string& s) {
    return s == NO_SERVICE || inList(s, SERVICE_TYPES, SERVICE_COUNT);
}

// YYYY-MM-DDThh:mm:ssZ with calendar-aware day check, years 2000-2100 (same range as Task 1)
inline bool isValidDateTime(const string& dt) {
    if (dt.size() != 20) return false;
    if (dt[4] != '-' || dt[7] != '-' || dt[10] != 'T' ||
        dt[13] != ':' || dt[16] != ':' || dt[19] != 'Z') return false;
    for (int i = 0; i < 19; i++) {
        if (i == 4 || i == 7 || i == 10 || i == 13 || i == 16) continue;
        if (!isDigitChar(dt[i])) return false;
    }
    int year  = (dt[0]-'0')*1000 + (dt[1]-'0')*100 + (dt[2]-'0')*10 + (dt[3]-'0');
    int month = (dt[5]-'0')*10 + (dt[6]-'0');
    int day   = (dt[8]-'0')*10 + (dt[9]-'0');
    int hour  = (dt[11]-'0')*10 + (dt[12]-'0');
    int min   = (dt[14]-'0')*10 + (dt[15]-'0');
    int sec   = (dt[17]-'0')*10 + (dt[18]-'0');
    if (year < MIN_ARRIVAL_YEAR || year > MAX_ARRIVAL_YEAR) return false;
    if (month < 1 || month > 12 || hour > 23 || min > 59 || sec > 59) return false;
    int daysInMonth[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    int maxDay = daysInMonth[month - 1] + ((month == 2 && leap) ? 1 : 0);
    return day >= 1 && day <= maxDay;
}

// Current UTC time as "YYYY-MM-DDThh:mm:ssZ" (portable: gmtime_s on Windows, gmtime_r elsewhere).
inline string currentUtcDateTime() {
    time_t now = time(nullptr);
    tm parts = tm();
#ifdef _WIN32
    if (gmtime_s(&parts, &now) != 0) return "2000-01-01T00:00:00Z";
#else
    if (gmtime_r(&now, &parts) == nullptr) return "2000-01-01T00:00:00Z";
#endif
    char buffer[24];
    snprintf(buffer, sizeof(buffer), "%04d-%02d-%02dT%02d:%02d:%02dZ",
             parts.tm_year + 1900, parts.tm_mon + 1, parts.tm_mday,
             parts.tm_hour, parts.tm_min, parts.tm_sec);
    return buffer;
}

// True when dt is a valid timestamp later than the current UTC time. Valid timestamps all have the
// same fixed width with the biggest unit first, so comparing the text compares the points in time.
inline bool isFutureDateTime(const string& dt) {
    return isValidDateTime(dt) && dt > currentUtcDateTime();
}

// Returns "" when the record is valid, otherwise the first problem found.
inline string validateParcel(const Parcel& p) {
    if (p.parcelID.empty() || p.recipientID.empty() || p.recipientName.empty() ||
        p.deliveryCompany.empty() || p.parcelType.empty() ||
        p.arrivalDateTime.empty() || p.status.empty() || p.serviceType.empty())
        return "Incomplete parcel information: no field may be empty.";
    if (!isValidParcelID(p.parcelID))
        return "Invalid Parcel ID (expected P000000AA, e.g. P000123AB).";
    if (!isValidRecipientID(p.recipientID))
        return "Invalid Recipient ID (expected R000000, e.g. R000045).";
    if (!isValidName(p.recipientName))
        return "Invalid Recipient Name (2-50 characters: letters, space and ' - . / @ only).";
    if (!isValidCompany(p.deliveryCompany))
        return "Invalid Delivery Company (2-30 characters: letters, digits, space and & - . only).";
    if (!isValidParcelType(p.parcelType))
        return "Invalid Parcel Type/Category.";
    if (!isValidServiceType(p.serviceType))
        return "Invalid Service Type.";
    if (!isValidDateTime(p.arrivalDateTime))
        return "Invalid Arrival Date/Time (expected a real UTC time like 2025-01-04T10:00:00Z, years 2000-2100).";
    if (isFutureDateTime(p.arrivalDateTime))
        return "Invalid Arrival Date/Time: it cannot be in the future.";
    if (!isValidStatus(p.status))
        return "Invalid Parcel Status.";
    return "";
}

#endif
