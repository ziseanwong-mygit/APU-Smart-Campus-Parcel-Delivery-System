// ParcelDisplay.hpp
// Purpose: ALL printing of parcels, tables and messages (ASCII only: tables use + - |). Functions here
// only read data and write to the console; they never change anything.
#pragma once

#include <string>

#include "Parcel.hpp"
#include "ParcelService.hpp"
#include "ParcelStorage.hpp"
#include "RecipientDirectory.hpp"
using namespace std;

namespace task1 {

// The boxed registration receipt (output O1): ID, recipient, company, type, arrival, status, time.
void printRegistrationRecord(const Parcel& parcel);

// A table of parcels: rows startIndex .. startIndex+pageSize-1 of the list (numbered from 1), with a footer
// "Showing a-b of N". Does nothing for an empty list. Callers page through long lists with startIndex.
void printParcelTable(const ParcelList& list, int startIndex, int pageSize);

// Every field of one parcel, including the route ("-" when not yet sorted) and the statuses it may move to.
void printParcelDetail(const Parcel& parcel);

// "[INFO] No parcels found for <what>." (what example: "recipient REC001").
void printEmptyResult(const string& what);

// ---- sorting and processing (R3) ----
// The next incoming parcel with the route the rules suggest and the priority it would get.
void printSortProposal(const Parcel& parcel, Route suggested);

// Output O4: the one-line result of a status change ("Parcel P1001: Pending -> Processing") in a box.
void printStatusChange(const string& message);

// Output O3: the parcel that was selected for processing, with its route and priority level.
void printSelectedForProcessing(const Parcel& parcel);

// Output O2: the pending parcels, numbered in processing order, with priority level and route.
void printPendingList(const ParcelList& pending);

// ---- records and reports (O5) ----
// The completed-records history (final status, time, note), exactly in the order given: the service
// returns it most recent first.
void printArchiveTable(const ArchiveEntry* entries, int count);

// How many parcels are in each status (counts is indexed by the status number), plus the total.
void printStatusSummary(const int counts[PARCEL_STATUS_COUNT], int total);

// Compact table of recent registrations. `recent` is oldest first (as the service returns it); the
// table shows the NEWEST first.
void printRecentRegistrations(const ParcelList& recent);

// Table of every recipient in the directory, and a detail view of one record.
void printRecipientTable(const RecipientDirectory& directory);
void printRecipientDetail(const RecipientRecord& record);

// "<what>: N loaded, M skipped (R rows read)" followed by up to maxWarnings warnings of the report
// ("and K more" if there are others). Used after loading, importing and at start-up.
void printLoadReport(const string& what, const LoadReport& report, int maxWarnings);

// The "data-structure statistics" screen: one line per measure, each labelled with its structure.
void printStructureStats(const StructureStats& stats);

// One-line messages: [INFO] information, [OK] something was done, [ERROR] it was refused. printError puts "[ERROR] " in front of every line of a multi-line message.
void printError(const string& message);
void printInfo(const string& message);
void printOk(const string& message);

}  // namespace task1
