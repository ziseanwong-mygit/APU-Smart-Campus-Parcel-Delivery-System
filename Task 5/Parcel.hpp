#ifndef PARCEL_HPP
#define PARCEL_HPP

#include <cstdio>
#include <ctime>
#include <string>
using namespace std;

// ---------------------------------------------------------------------------
// Shared parcel record and field validators (agreed team formats).
//   Parcel ID  : P1001 (P + 4-6 digits)   Recipient ID : REC001 (REC + 3-6 digits)
//   Date/Time  : YYYY-MM-DD hh:mm (team format, local time, e.g. 2026-11-06 09:00)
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
// Team style: P + 4 to 6 digits, e.g. P1001.
inline bool isValidParcelID(const string& id) {
    if (id.size() < 5 || id.size() > 7 || id[0] != 'P') return false;
    for (size_t i = 1; i < id.size(); i++) if (!isDigitChar(id[i])) return false;
    return true;
}

// Team style: REC + 3 to 6 digits, e.g. REC001.
inline bool isValidRecipientID(const string& id) {
    if (id.size() < 6 || id.size() > 9 || id.compare(0, 3, "REC") != 0) return false;
    for (size_t i = 3; i < id.size(); i++) if (!isDigitChar(id[i])) return false;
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

// "YYYY-MM-DD hh:mm" (team format, same as the CSV files) with a calendar-aware day check, years 2000-2100.
inline bool isValidDateTime(const string& dt) {
    if (dt.size() != 16) return false;
    if (dt[4] != '-' || dt[7] != '-' || dt[10] != ' ' || dt[13] != ':') return false;
    for (int i = 0; i < 16; i++) {
        if (i == 4 || i == 7 || i == 10 || i == 13) continue;
        if (!isDigitChar(dt[i])) return false;
    }
    int year  = (dt[0]-'0')*1000 + (dt[1]-'0')*100 + (dt[2]-'0')*10 + (dt[3]-'0');
    int month = (dt[5]-'0')*10 + (dt[6]-'0');
    int day   = (dt[8]-'0')*10 + (dt[9]-'0');
    int hour  = (dt[11]-'0')*10 + (dt[12]-'0');
    int min   = (dt[14]-'0')*10 + (dt[15]-'0');
    if (year < MIN_ARRIVAL_YEAR || year > MAX_ARRIVAL_YEAR) return false;
    if (month < 1 || month > 12 || hour > 23 || min > 59) return false;
    int daysInMonth[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    int maxDay = daysInMonth[month - 1] + ((month == 2 && leap) ? 1 : 0);
    return day >= 1 && day <= maxDay;
}

// Current LOCAL time as "YYYY-MM-DD hh:mm". The team's CSV files and Tasks 2 and 4 all write local
// time, so the "not in the future" check must compare against local time too.
inline string currentLocalDateTime() {
    time_t now = time(nullptr);
    tm parts = tm();
#ifdef _WIN32
    if (localtime_s(&parts, &now) != 0) return "2000-01-01 00:00";
#else
    if (localtime_r(&now, &parts) == nullptr) return "2000-01-01 00:00";
#endif
    char buffer[24];
    snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d",
             parts.tm_year + 1900, parts.tm_mon + 1, parts.tm_mday,
             parts.tm_hour, parts.tm_min);
    return buffer;
}

// True when dt is a valid timestamp later than the current local time. Valid timestamps all have the
// same fixed width with the biggest unit first, so comparing the text compares the points in time.
inline bool isFutureDateTime(const string& dt) {
    return isValidDateTime(dt) && dt > currentLocalDateTime();
}

// Returns "" when the record is valid, otherwise the first problem found.
inline string validateParcel(const Parcel& p) {
    if (p.parcelID.empty() || p.recipientID.empty() || p.recipientName.empty() ||
        p.deliveryCompany.empty() || p.parcelType.empty() ||
        p.arrivalDateTime.empty() || p.status.empty() || p.serviceType.empty())
        return "Incomplete parcel information: no field may be empty.";
    if (!isValidParcelID(p.parcelID))
        return "Invalid Parcel ID (expected P + 4-6 digits, e.g. P1001).";
    if (!isValidRecipientID(p.recipientID))
        return "Invalid Recipient ID (expected REC + 3-6 digits, e.g. REC001).";
    if (!isValidName(p.recipientName))
        return "Invalid Recipient Name (2-50 characters: letters, space and ' - . / @ only).";
    if (!isValidCompany(p.deliveryCompany))
        return "Invalid Delivery Company (2-30 characters: letters, digits, space and & - . only).";
    if (!isValidParcelType(p.parcelType))
        return "Invalid Parcel Type/Category.";
    if (!isValidServiceType(p.serviceType))
        return "Invalid Service Type.";
    if (!isValidDateTime(p.arrivalDateTime))
        return "Invalid Arrival Date/Time (expected a real time like 2026-11-06 09:00, years 2000-2100).";
    if (isFutureDateTime(p.arrivalDateTime))
        return "Invalid Arrival Date/Time: it cannot be in the future.";
    if (!isValidStatus(p.status))
        return "Invalid Parcel Status.";
    return "";
}

#endif
