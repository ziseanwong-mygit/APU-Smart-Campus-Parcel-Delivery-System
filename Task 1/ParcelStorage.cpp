// ParcelStorage.cpp
// Purpose: implementation of the native parcel CSV save/load (see ParcelStorage.hpp).
//
// NOTE for the Decision log: parseNativeRow below assigns Parcel::status directly. That is deliberate and
// allowed: loading a file RESTORES a saved state, it does not change one, so there is no transition to
// check (the file may legitimately contain a parcel that is already Processing). Every real status CHANGE
// still goes through ParcelService::transitionTo.
#include "ParcelStorage.hpp"

#include <cctype>
#include <cstdio>
#include <fstream>

#include "DateTimeUtil.hpp"
#include "StringUtil.hpp"
#include "Validator.hpp"
using namespace std;

namespace task1 {

namespace {

// The file is the team's shared Parcels.csv (10 columns, Task 1's parcel record is the base). Task 1 is its only
// writer. Dates are local time "YYYY-MM-DD hh:mm"; inside Task 1 they are "YYYY-MM-DDThh:mm:ssZ" text (the same
// digits, nothing is converted). Type, status and route use the display names ("Standard Parcel",
// "Ready for Collection", "Return to Sender"); the upper-case tokens are still accepted when reading.
// A blank Route or LastUpdated is allowed (the route is rebuilt after loading; last-updated = arrival time).
constexpr int PARCEL_FIELD_COUNT = 10;
const char* const HEADER_LINE =
    "ParcelID,RecipientID,RecipientName,DeliveryCompany,ParcelType,ArrivalDateTime,ParcelStatus,Route,LastUpdated,Remarks";
const char* const UTF8_BOM = "\xEF\xBB\xBF";   // some editors put these 3 bytes at the start of a file

// Last line of defence: a field must never contain a comma, a quote or a control character. The
// Validator already refuses them, so this only changes anything for a record that bypassed it.
string csvSafe(const string& text) {
    string out = text;
    for (size_t i = 0; i < out.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(out[i]);
        if (out[i] == ',') {
            out[i] = ';';
        } else if (out[i] == '"') {
            out[i] = '\'';
        } else if (iscntrl(c) != 0) {
            out[i] = ' ';
        }
    }
    return out;
}

// True (and `reason` set) when `check` failed. Lets parseNativeRow chain its checks with ||.
bool problem(const OpResult& check, string& reason) {
    if (!check.ok) {
        reason = check.message;
    }
    return !check.ok;
}

// Type and status: the team files use the display names, older Task 1 files used upper-case tokens.
bool parseType(const string& text, ParcelType& out) {
    for (int i = 0; i < PARCEL_TYPE_COUNT; ++i) {
        if (equalsIgnoreCase(trim(text), toDisplay(static_cast<ParcelType>(i)))) {
            out = static_cast<ParcelType>(i);
            return true;
        }
    }
    return fromToken(text, out);
}

bool parseStatus(const string& text, ParcelStatus& out) {
    for (int i = 0; i < PARCEL_STATUS_COUNT; ++i) {
        if (equalsIgnoreCase(trim(text), toDisplay(static_cast<ParcelStatus>(i)))) {
            out = static_cast<ParcelStatus>(i);
            return true;
        }
    }
    return fromToken(text, out);
}

bool parseRoute(const string& text, Route& out) {
    for (int i = 0; i < ROUTE_COUNT; ++i) {
        if (equalsIgnoreCase(trim(text), toDisplay(static_cast<Route>(i)))) {
            out = static_cast<Route>(i);
            return true;
        }
    }
    return fromToken(text, out);
}

// "2026-11-06T09:00:00Z" -> "2026-11-06 09:00" (the team file format).
string toTeamDateTime(const string& iso) {
    if (iso.size() < 16) {
        return iso;
    }
    return iso.substr(0, 10) + " " + iso.substr(11, 5);
}

// Turns the 10 fields of one row into a Parcel. Returns false with the reason if any field is wrong.
bool parseNativeRow(const string raw[], Parcel& parcel, string& reason) {
    string f[PARCEL_FIELD_COUNT];
    for (int i = 0; i < PARCEL_FIELD_COUNT; ++i) {
        f[i] = trim(raw[i]);
    }
    if (problem(validateParcelId(f[0]), reason) || problem(validateRecipientId(f[1]), reason) ||
        problem(validateRecipientName(f[2]), reason) || problem(validateCompany(f[3]), reason) ||
        problem(validateArrival(f[5], false), reason) || problem(validateRemarks(f[9]), reason)) {
        return false;   // false = a saved file is never rejected for a "future" arrival time
    }
    if (!parseType(f[4], parcel.type)) {
        reason = "Invalid parcel type '" + f[4] + "'";
        return false;
    }
    if (!parseStatus(f[6], parcel.status)) {
        reason = "Invalid status '" + f[6] + "'";
        return false;
    }
    parcel.parcelId = normalizeParcelId(f[0]);
    parcel.recipientId = normalizeRecipientId(f[1]);
    parcel.recipientName = normalizeName(f[2]);
    parcel.deliveryCompany = collapseSpaces(f[3]);
    normalizeDateTimeInput(f[5], parcel.arrivalDateTime);   // checked by validateArrival above
    if (f[7].empty()) {
        parcel.route = Route::None;   // repairRoute rebuilds it after loading
    } else if (!parseRoute(f[7], parcel.route)) {
        reason = "Invalid route '" + f[7] + "'";
        return false;
    }
    if (f[8].empty()) {
        parcel.lastUpdated = parcel.arrivalDateTime;
    } else if (!normalizeDateTimeInput(f[8], parcel.lastUpdated)) {
        reason = "Invalid last-updated date/time '" + f[8] + "'";
        return false;
    }
    parcel.remarks = f[9];
    return true;
}

}  // namespace

void LoadReport::addWarning(int lineNumber, const string& text) {
    if (warningCount < MAX_STORED_WARNINGS) {
        warnings[warningCount++] = "line " + to_string(lineNumber) + ": " + text;
    } else {
        ++moreWarnings;
    }
}

void LoadReport::recordRow(int lineNumber, bool accepted, const string& message) {
    if (accepted) {
        ++loaded;
    } else {
        ++skipped;
    }
    if (!message.empty()) {
        addWarning(lineNumber, message);
    }
}

OpResult saveParcels(const string& path, const ParcelList& parcels) {
    const string tempPath = path + ".tmp";
    {
        ofstream file(tempPath);
        if (!file) {
            return OpResult::fail("Cannot write the parcel file (is the folder there?): " + tempPath);
        }
        file << HEADER_LINE << "\n";
        for (int i = 0; i < parcels.count; ++i) {
            const Parcel& p = *parcels.at(i);
            file << csvSafe(p.parcelId) << ',' << csvSafe(p.recipientId) << ',' << csvSafe(p.recipientName) << ','
                 << csvSafe(p.deliveryCompany) << ',' << toDisplay(p.type) << ',' << toTeamDateTime(p.arrivalDateTime) << ','
                 << toDisplay(p.status) << ',' << toDisplay(p.route) << ',' << toTeamDateTime(p.lastUpdated) << ','
                 << csvSafe(p.remarks) << "\n";
        }
        file.flush();
        file.close();
        if (file.fail()) {
            remove(tempPath.c_str());
            return OpResult::fail("Writing the parcel file failed: " + tempPath);
        }
    }
    // The temporary file is complete. Only now is the old file replaced.
    remove(path.c_str());   // fails harmlessly when there is no old file yet
    if (rename(tempPath.c_str(), path.c_str()) != 0) {
        return OpResult::fail("Could not replace " + path + "; the saved data is in " + tempPath);
    }
    return OpResult::success();
}

OpResult loadParcels(const string& path, ParcelCallback onParcel, void* context, LoadReport& report) {
    report = LoadReport();
    ifstream file(path);
    if (!file) {
        return OpResult::success("No parcel file found (" + path + "): starting with no parcels. "
                                 "It will be created the first time data is saved.");
    }
    report.fileFound = true;
    string line;
    string fields[PARCEL_FIELD_COUNT];
    int lineNumber = 0;
    while (getline(file, line)) {
        ++lineNumber;
        if (lineNumber == 1 && line.compare(0, 3, UTF8_BOM) == 0) {
            line.erase(0, 3);
        }
        line = trim(line);   // also removes the '\r' of Windows line endings
        if (line.empty()) {
            continue;
        }
        const int count = splitOnComma(line, fields, PARCEL_FIELD_COUNT);
        if (equalsIgnoreCase(trim(fields[0]), "parcelId")) {
            continue;   // the header row
        }
        ++report.rowsRead;
        string message;
        Parcel parcel;
        bool accepted = false;
        if (count != PARCEL_FIELD_COUNT) {
            message = "expected " + to_string(PARCEL_FIELD_COUNT) + " columns but found " + to_string(count);
        } else if (parseNativeRow(fields, parcel, message)) {
            message.clear();
            accepted = onParcel(parcel, context, message);   // the callback explains a refusal in `message`
        }
        report.recordRow(lineNumber, accepted, message);
    }
    if (file.bad()) {
        return OpResult::fail("Reading the parcel file failed: " + path);
    }
    return OpResult::success();
}

}  // namespace task1
