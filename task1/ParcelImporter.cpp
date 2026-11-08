// ParcelImporter.cpp
// Purpose: implementation of the workbook CSV importer (see ParcelImporter.hpp).
//
// NOTE for the Decision log: like the native loader, buildParcel assigns Parcel::status directly. An
// import restores a state that was recorded elsewhere; it is not a status change, so transitionTo
// (which enforces the transition table) is not involved.
#include "ParcelImporter.hpp"

#include <fstream>

#include "DateTimeUtil.hpp"
#include "ParcelRules.hpp"
#include "StringUtil.hpp"
#include "Validator.hpp"
using namespace std;

namespace task1 {

namespace {

// The columns we read, in the order of COLUMN_NAMES. The first REQUIRED_COLUMNS of them must exist.
enum Column {
    COL_PARCEL_ID, COL_RECIPIENT_ID, COL_RECIPIENT_NAME, COL_COMPANY, COL_TYPE, COL_ARRIVAL, COL_STATUS,
    COL_CATEGORY, COL_NOTES, COLUMN_TOTAL
};
constexpr int REQUIRED_COLUMNS = COL_CATEGORY;   // columns before COL_CATEGORY are required
const char* const COLUMN_NAMES[COLUMN_TOTAL] = {"ParcelID", "RecipientID", "RecipientName", "DeliveryCompany",
                                                "ParcelType", "ArrivalDateTime", "ParcelStatus", "CategoryID",
                                                "HandlingNotes"};
const char* const UTF8_BOM = "\xEF\xBB\xBF";

// Where each wanted column is in this file's header (-1 = not present).
struct ColumnMap {
    int index[COLUMN_TOTAL];
};

// Reads the header cells and fills `map`. Returns the names of the missing REQUIRED columns ("" if none).
string mapColumns(const string header[], int headerCount, ColumnMap& map) {
    string missing;
    const int usable = headerCount < MAX_IMPORT_COLUMNS ? headerCount : MAX_IMPORT_COLUMNS;
    for (int c = 0; c < COLUMN_TOTAL; ++c) {
        map.index[c] = -1;
        for (int i = 0; i < usable && map.index[c] < 0; ++i) {
            if (equalsIgnoreCase(trim(header[i]), COLUMN_NAMES[c])) {
                map.index[c] = i;
            }
        }
        if (map.index[c] < 0 && c < REQUIRED_COLUMNS) {
            missing += (missing.empty() ? "" : ", ");
            missing += COLUMN_NAMES[c];
        }
    }
    return missing;
}

// The trimmed text of a column, or "" when the column is absent or the row is too short.
string cellOf(const string row[], int rowCount, const ColumnMap& map, Column column) {
    const int i = map.index[column];
    return (i >= 0 && i < rowCount && i < MAX_IMPORT_COLUMNS) ? trim(row[i]) : "";
}

// True when one of the cells equals `text` (ignoring case and spaces).
bool hasCell(const string row[], int count, const char* text) {
    const int usable = count < MAX_IMPORT_COLUMNS ? count : MAX_IMPORT_COLUMNS;
    for (int i = 0; i < usable; ++i) {
        if (equalsIgnoreCase(trim(row[i]), text)) {
            return true;
        }
    }
    return false;
}

bool allBlank(const string row[], int count) {
    const int usable = count < MAX_IMPORT_COLUMNS ? count : MAX_IMPORT_COLUMNS;
    for (int i = 0; i < usable; ++i) {
        if (!isBlank(row[i])) {
            return false;
        }
    }
    return true;
}

bool problem(const OpResult& check, string& reason) {
    if (!check.ok) {
        reason = check.message;
    }
    return !check.ok;
}

// The route the workbook does not store, derived from the status (DATASET_MAPPING section 3).
Route deriveRoute(const Parcel& parcel) {
    switch (parcel.status) {
        case ParcelStatus::Received:
        case ParcelStatus::Cancelled:      return Route::None;
        case ParcelStatus::OnHold:         return Route::Hold;
        case ParcelStatus::Returned:       return Route::ReturnToSender;
        case ParcelStatus::OutForDelivery: return Route::Delivery;
        default:                           return suggestRoute(parcel);
    }
}

// Checks the optional CategoryID against the type. Returns false with the reason on a mismatch.
bool categoryMatches(const string& categoryId, ParcelType type, string& reason) {
    if (categoryId.empty()) {
        return true;
    }
    ParcelType categoryType = ParcelType::Standard;
    if (!typeFromCategoryId(categoryId, categoryType)) {
        reason = "Unknown category '" + categoryId + "'";
        return false;
    }
    if (categoryType != type) {
        reason = "Category " + categoryId + " does not match the parcel type " + toDisplay(type);
        return false;
    }
    return true;
}

// Turns one data row into a Parcel. Returns false with the reason if any cell is wrong.
bool buildParcel(const string row[], int rowCount, const ColumnMap& map, Parcel& parcel, string& reason) {
    const string id = cellOf(row, rowCount, map, COL_PARCEL_ID);
    const string recipientId = cellOf(row, rowCount, map, COL_RECIPIENT_ID);
    const string name = cellOf(row, rowCount, map, COL_RECIPIENT_NAME);
    const string company = cellOf(row, rowCount, map, COL_COMPANY);
    const string arrival = cellOf(row, rowCount, map, COL_ARRIVAL);
    string notes = cellOf(row, rowCount, map, COL_NOTES);
    for (size_t i = 0; i < notes.size(); ++i) {
        if (notes[i] == ',') {
            notes[i] = ';';   // a quoted comma is allowed in the workbook, but not in our files
        }
    }
    if (problem(validateParcelId(id), reason) || problem(validateRecipientId(recipientId), reason) ||
        problem(validateRecipientName(name), reason) || problem(validateCompany(company), reason) ||
        problem(validateArrival(arrival, false), reason) || problem(validateRemarks(notes), reason)) {
        return false;   // false = old workbook times are never rejected for being "in the future"
    }
    const string typeText = cellOf(row, rowCount, map, COL_TYPE);
    const string statusText = cellOf(row, rowCount, map, COL_STATUS);
    if (!fromDisplay(typeText, parcel.type)) {
        reason = "Unknown parcel type '" + typeText + "'";
        return false;
    }
    if (!fromDisplay(statusText, parcel.status)) {
        reason = "Unknown status '" + statusText + "'";
        return false;
    }
    if (!categoryMatches(cellOf(row, rowCount, map, COL_CATEGORY), parcel.type, reason)) {
        return false;
    }
    parcel.parcelId = normalizeParcelId(id);
    parcel.recipientId = normalizeRecipientId(recipientId);
    parcel.recipientName = normalizeName(name);
    parcel.deliveryCompany = collapseSpaces(company);
    normalizeDateTimeInput(arrival, parcel.arrivalDateTime);   // checked by validateArrival above
    parcel.lastUpdated = parcel.arrivalDateTime;               // the workbook has no "last updated" column
    parcel.remarks = notes;
    parcel.route = deriveRoute(parcel);
    return true;
}

// How many columns a data row needs: up to the last REQUIRED column of this file's header.
int requiredWidth(const ColumnMap& map) {
    int needed = 0;
    for (int c = 0; c < REQUIRED_COLUMNS; ++c) {
        needed = map.index[c] + 1 > needed ? map.index[c] + 1 : needed;
    }
    return needed;
}

// One data row: build the parcel, let the callback accept or refuse it, record the outcome.
void importRow(int lineNumber, const string row[], int count, const ColumnMap& map, ParcelCallback onParcel,
               void* context, LoadReport& report) {
    ++report.rowsRead;
    string message;
    Parcel parcel;
    bool accepted = false;
    const int needed = requiredWidth(map);
    if (count < needed) {
        message = "too few columns (found " + to_string(count) + ", need " + to_string(needed) + ")";
    } else if (buildParcel(row, count, map, parcel, message)) {
        message.clear();
        accepted = onParcel(parcel, context, message);   // duplicates, recipient checks ... explained in `message`
    }
    report.recordRow(lineNumber, accepted, message);
}

}  // namespace

int splitCsvLineQuoted(const string& line, string fields[], int maxFields) {
    int count = 0;
    string current;
    bool inQuotes = false;
    for (size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (inQuotes) {
            if (c != '"') {
                current += c;
            } else if (i + 1 < line.size() && line[i + 1] == '"') {
                current += '"';   // "" inside quotes is one literal quote
                ++i;
            } else {
                inQuotes = false;
            }
        } else if (c == '"') {
            inQuotes = true;
        } else if (c == ',') {
            if (count < maxFields) {
                fields[count] = current;
            }
            ++count;
            current.clear();
        } else {
            current += c;
        }
    }
    if (count < maxFields) {
        fields[count] = current;   // the last piece has no comma after it
    }
    return count + 1;
}

OpResult importWorkbookCsv(const string& path, ParcelCallback onParcel, void* context, LoadReport& report) {
    report = LoadReport();
    ifstream file(path);
    if (!file) {
        return OpResult::fail("Cannot open the file: " + path);
    }
    report.fileFound = true;
    string line;
    string cells[MAX_IMPORT_COLUMNS];
    int lineNumber = 0;
    ColumnMap map;
    bool headerFound = false;
    while (getline(file, line)) {
        ++lineNumber;
        if (lineNumber == 1 && line.compare(0, 3, UTF8_BOM) == 0) {
            line.erase(0, 3);
        }
        line = trim(line);   // also removes the '\r' of Windows line endings
        if (line.empty()) {
            continue;
        }
        const int count = splitCsvLineQuoted(line, cells, MAX_IMPORT_COLUMNS);
        if (!headerFound) {
            // Title and instruction rows come first; the header is the first line with a ParcelID cell
            // (anywhere in the line, because the column order may differ).
            if (hasCell(cells, count, COLUMN_NAMES[COL_PARCEL_ID])) {
                const string missing = mapColumns(cells, count, map);
                if (!missing.empty()) {
                    return OpResult::fail("The header line is missing required column(s): " + missing);
                }
                headerFound = true;
            }
            continue;
        }
        if (allBlank(cells, count)) {
            continue;   // the Excel sheet pads empty rows with commas
        }
        importRow(lineNumber, cells, count, map, onParcel, context, report);
    }
    if (!headerFound) {
        return OpResult::fail("No header line containing ParcelID was found in " + path);
    }
    return OpResult::success();
}

}  // namespace task1
