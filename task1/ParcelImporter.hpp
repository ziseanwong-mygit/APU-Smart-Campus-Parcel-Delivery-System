// ParcelImporter.hpp
// Purpose: imports the team reference workbook's Parcels sheet saved as CSV (docs/DATASET_MAPPING.md
// sections 3 and 5). No console output. Like the native loader it hands every valid row to a callback
// (see ParcelStorage.hpp), so the same acceptance rules and structure rebuild apply to both.
#pragma once

#include <string>

#include "ParcelStorage.hpp"
using namespace std;

namespace task1 {

// Columns looked at in the header line; further columns are ignored.
constexpr int MAX_IMPORT_COLUMNS = 30;

// Splits one CSV line, understanding "quoted, fields" and "" as an escaped quote (the importer needs this
// because Excel quotes cells that contain commas; the native loader stays simple).
// Params: fields receives the first maxFields pieces. Returns: the TRUE number of pieces (an empty line
// gives 1 empty piece). A cell that spans several lines is not supported.
int splitCsvLineQuoted(const string& line, string fields[], int maxFields);

// Imports the file at `path`. Tolerates a UTF-8 BOM, \r\n line endings, title rows above the header line
// (the first line that has a "ParcelID" cell), padded empty cells and any column order (columns are
// found by header name). Required columns: ParcelID, RecipientID, RecipientName, DeliveryCompany,
// ParcelType, ArrivalDateTime, ParcelStatus. Optional: CompanyID (ignored), CategoryID (cross-checked
// against the type), HandlingNotes (becomes the remarks; commas become ';').
// A bad row is skipped with a "line N: reason" warning. Returns fail (and calls nothing) if the file cannot
// be opened, has no header line (no ParcelID cell) or lacks a required column. Route and lastUpdated are derived as in
// DATASET_MAPPING section 3. O(n)
OpResult importWorkbookCsv(const string& path, ParcelCallback onParcel, void* context, LoadReport& report);

}  // namespace task1
