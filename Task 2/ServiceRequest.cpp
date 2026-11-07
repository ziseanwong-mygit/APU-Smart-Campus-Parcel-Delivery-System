// ServiceRequest.cpp
// Purpose: Implementation of string/CSV helpers, field validators, and the
// multi-factor priority scoring & FCFS tie-breaking rules for Task 2.
// Author: Lim Shu Ye (TP077096)
#include "ServiceRequest.hpp"

#include <ctime>

namespace task2 {

bool isDigitCharT2(char c) {
    return c >= '0' && c <= '9';
}

bool isUpperCharT2(char c) {
    return c >= 'A' && c <= 'Z';
}

bool isAlphaCharT2(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

string trimStr(const string& s) {
    size_t first = s.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

string toUpperStr(const string& s) {
    string out = s;
    for (size_t i = 0; i < out.size(); ++i) {
        if (out[i] >= 'a' && out[i] <= 'z') {
            out[i] = out[i] - 'a' + 'A';
        }
    }
    return out;
}

bool equalsIgnoreCaseStr(const string& a, const string& b) {
    return toUpperStr(trimStr(a)) == toUpperStr(trimStr(b));
}

bool containsIgnoreCaseStr(const string& haystack, const string& needle) {
    return toUpperStr(haystack).find(toUpperStr(needle)) != string::npos;
}

string currentLocalTimestamp() {
    time_t now = time(NULL);
    tm* local = localtime(&now);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", local);
    return string(buf);
}

string fitColumn(const string& text, int width) {
    if ((int)text.size() <= width) return text;
    if (width <= 3) return text.substr(0, width);
    return text.substr(0, width - 3) + "...";
}

string csvEscapeField(const string& value) {
    bool needQuotes = value.find(',') != string::npos ||
                      value.find('"') != string::npos ||
                      value.find('\n') != string::npos ||
                      value.find('\r') != string::npos;
    if (!needQuotes) return value;
    string out = "\"";
    for (size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '"') out += "\"\"";
        else out += value[i];
    }
    out += "\"";
    return out;
}

void parseCSVRow(const string& line, string fields[], int maxFields, int& count) {
    count = 0;
    string cur;
    bool inQuotes = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char ch = line[i];
        if (ch == '"') {
            if (inQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                cur += '"';
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (ch == ',' && !inQuotes) {
            if (count < maxFields) fields[count++] = trimStr(cur);
            cur.clear();
        } else if (ch != '\r') {
            cur += ch;
        }
    }
    if (count < maxFields) fields[count++] = trimStr(cur);
}

string extractParcelNumericKey(const string& parcelID) {
    string up = toUpperStr(trimStr(parcelID));
    if (up.empty() || up[0] != 'P') return up;
    string digits;
    for (size_t i = 1; i < up.size(); ++i) {
        if (isDigitCharT2(up[i])) digits += up[i];
        else break;
    }
    while (digits.size() > 1 && digits[0] == '0') digits.erase(0, 1);
    return "P#" + digits;
}

bool sameParcelID(const string& idA, const string& idB) {
    if (equalsIgnoreCaseStr(idA, idB)) return true;
    return extractParcelNumericKey(idA) == extractParcelNumericKey(idB);
}

string extractRecipientNumericKey(const string& recID) {
    string up = toUpperStr(trimStr(recID));
    string digits;
    for (size_t i = 0; i < up.size(); ++i) {
        if (isDigitCharT2(up[i])) digits += up[i];
    }
    while (digits.size() > 1 && digits[0] == '0') digits.erase(0, 1);
    return digits.empty() ? up : ("R#" + digits);
}

bool sameRecipientID(const string& idA, const string& idB) {
    if (equalsIgnoreCaseStr(idA, idB)) return true;
    return extractRecipientNumericKey(idA) == extractRecipientNumericKey(idB);
}

bool isValidRequestIDFormat(const string& reqID) {
    string up = toUpperStr(trimStr(reqID));
    if (up.size() >= 5 && up.substr(0, 3) == "REQ") {
        for (size_t i = 3; i < up.size(); ++i)
            if (!isDigitCharT2(up[i])) return false;
        return true;
    }
    if (up.size() >= 4 && up.substr(0, 2) == "SR") {
        for (size_t i = 2; i < up.size(); ++i)
            if (!isDigitCharT2(up[i])) return false;
        return true;
    }
    return false;
}

bool isValidParcelIDFormat(const string& parcelID) {
    string up = toUpperStr(trimStr(parcelID));
    if (up.size() < 4 || up[0] != 'P') return false;
    bool allDigitsAfterP = true;
    for (size_t i = 1; i < up.size(); ++i) {
        if (!isDigitCharT2(up[i])) {
            allDigitsAfterP = false;
            break;
        }
    }
    if (allDigitsAfterP && up.size() >= 4 && up.size() <= 7) return true;
    if (up.size() == 9) {
        for (int i = 1; i <= 6; ++i)
            if (!isDigitCharT2(up[i])) return false;
        return isUpperCharT2(up[7]) && isUpperCharT2(up[8]);
    }
    return false;
}

bool isValidServiceTypeName(const string& st) {
    for (int i = 0; i < SERVICE_TYPE_COUNT; ++i) {
        if (st == VALID_SERVICE_TYPES[i]) return true;
    }
    return false;
}

bool isValidRequestStatusName(const string& status) {
    for (int i = 0; i < REQUEST_STATUS_COUNT; ++i) {
        if (status == VALID_REQUEST_STATUSES[i]) return true;
    }
    return false;
}

int calculatePriorityScore(const string& serviceType,
                           const string& parcelType,
                           const string& requestDetails) {
    int base = 20;
    if (serviceType == "Special Handling") base = 50;
    else if (serviceType == "Re-delivery") base = 40;
    else if (serviceType == "Campus Delivery") base = 30;
    else if (serviceType == "Recipient Collection") base = 20;
    else if (serviceType == "Return to Sender") base = 10;

    int bonus = 0;
    if (parcelType == "Fragile Parcel" || parcelType == "Special-Handling Parcel" ||
        containsIgnoreCaseStr(requestDetails, "urgent") ||
        containsIgnoreCaseStr(requestDetails, "inspection") ||
        containsIgnoreCaseStr(requestDetails, "exam") ||
        containsIgnoreCaseStr(requestDetails, "calibration")) {
        bonus = 5;
    }
    return base + bonus;
}

string priorityTierLabel(int score) {
    if (score >= 50) return "CRITICAL (Tier 1 - Special Handling)";
    if (score >= 40) return "HIGH     (Tier 2 - Re-delivery)";
    if (score >= 30) return "MEDIUM   (Tier 3 - Campus Delivery)";
    if (score >= 20) return "NORMAL   (Tier 4 - Recipient Collection)";
    return "LOW      (Tier 5 - Return to Sender)";
}

// Multi-factor priority comparison with deterministic FCFS tie-breaking:
// 1. Higher priorityScore wins.
// 2. If priorityScore is equal (Equivalent Processing Conditions), earlier requestDateTime wins.
// 3. If requestDateTime is also equal, lower arrivalSeq wins.
bool hasHigherPriority(const ServiceRequestRecord& a, const ServiceRequestRecord& b) {
    if (a.priorityScore != b.priorityScore) {
        return a.priorityScore > b.priorityScore;
    }
    if (a.requestDateTime != b.requestDateTime) {
        return a.requestDateTime < b.requestDateTime;
    }
    return a.arrivalSeq < b.arrivalSeq;
}

// Default weak/fallback implementations when Task 2 is compiled standalone
// (Without main.cpp's #define INTEGRATED_SYSTEM_BUILD)
#ifndef INTEGRATED_SYSTEM_BUILD
string syncTask2AssignResource(const string&, const string&, const string&, string& outNote) {
    outNote = "Standalone Task 2 mode (Task 3 not linked).";
    return "";
}
bool syncTask2ReleaseResource(const string&, const string&, string&, string&) {
    return false;
}
void syncTask2UpdateParcel(const string&, const string&, const string&) {}
void syncTask2RecordActivity(const string&, const string&, const string&, const string&,
                             const string&, const string&, const string&, const string&,
                             const string&, const string&, const string&, const string&, bool) {}
#endif

} // namespace task2
