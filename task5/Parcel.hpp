#ifndef PARCEL_HPP
#define PARCEL_HPP

#include <string>
using namespace std;

// ---------------------------------------------------------------------------
// Shared parcel record and field validators (agreed team formats).
//   Parcel ID  : P000000AA          Recipient ID : R000000
//   Date/Time  : ISO 8601 YYYY-MM-DDThh:mm:ssZ
// Parcel Category is the same field as Parcel Type.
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

inline bool isValidName(const string& name) {
    if (name.empty() || name.size() > 50) return false;
    if (name[0] == ' ' || name[name.size() - 1] == ' ') return false;
    for (size_t i = 0; i < name.size(); i++) {
        char c = name[i];
        if (!isLetterChar(c) && c != ' ' && c != '-' && c != '.' && c != '\'')
            return false;
    }
    return true;
}

inline bool isValidCompany(const string& company) {
    if (company.empty() || company.size() > 30) return false;
    if (company[0] == ' ' || company[company.size() - 1] == ' ') return false;
    for (size_t i = 0; i < company.size(); i++) {
        char c = company[i];
        if (!isLetterChar(c) && !isDigitChar(c) && c != ' ' && c != '-' && c != '&')
            return false;
    }
    return true;
}

inline bool isValidParcelType(const string& t) { return inList(t, PARCEL_TYPES, PARCEL_TYPE_COUNT); }
inline bool isValidStatus(const string& s)     { return inList(s, PARCEL_STATUSES, STATUS_COUNT); }
inline bool isValidServiceType(const string& s) {
    return s == NO_SERVICE || inList(s, SERVICE_TYPES, SERVICE_COUNT);
}

// YYYY-MM-DDThh:mm:ssZ with calendar-aware day check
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
    if (month < 1 || month > 12 || hour > 23 || min > 59 || sec > 59) return false;
    int daysInMonth[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    int maxDay = daysInMonth[month - 1] + ((month == 2 && leap) ? 1 : 0);
    return day >= 1 && day <= maxDay;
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
        return "Invalid Recipient Name (letters, spaces, - . ' only; max 50).";
    if (!isValidCompany(p.deliveryCompany))
        return "Invalid Delivery Company (letters, digits, space, - & only; max 30).";
    if (!isValidParcelType(p.parcelType))
        return "Invalid Parcel Type/Category.";
    if (!isValidServiceType(p.serviceType))
        return "Invalid Service Type.";
    if (!isValidDateTime(p.arrivalDateTime))
        return "Invalid Arrival Date/Time (expected 2025-01-04T10:00:00Z).";
    if (!isValidStatus(p.status))
        return "Invalid Parcel Status.";
    return "";
}

#endif
