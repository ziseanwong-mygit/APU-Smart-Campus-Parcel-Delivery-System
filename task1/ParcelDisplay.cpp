// ParcelDisplay.cpp
// Purpose: implementation of the console output helpers (see ParcelDisplay.hpp).
#include "ParcelDisplay.hpp"

#include <iomanip>
#include <iostream>
#include <sstream>

#include "ParcelRules.hpp"
#include "StatusRules.hpp"
#include "StringUtil.hpp"
using namespace std;

namespace task1 {

namespace {

// The receipt box is 50 characters wide: "| " + 16-wide label + ": " + 28-wide value + " |".
constexpr size_t BOX_INNER_WIDTH = 48;
constexpr size_t LABEL_WIDTH = 16;
constexpr size_t VALUE_WIDTH = 28;

// "2026-11-06T09:15:00Z" is shown as "2026-11-06 09:15" (the seconds are rarely useful on screen).
// Text that is not a full ISO time is shown unchanged.
string shortArrival(const string& iso) {
    constexpr size_t DATE_LEN = 10;      // "2026-11-06"
    constexpr size_t TIME_START = 11;    // the "09:15" part starts after the 'T'
    constexpr size_t TIME_LEN = 5;
    if (iso.size() < TIME_START + TIME_LEN) {
        return iso;
    }
    return iso.substr(0, DATE_LEN) + " " + iso.substr(TIME_START, TIME_LEN);
}

// Text cut or padded to exactly `width` characters, so table columns line up.
string cell(const string& text, size_t width) {
    return padRight(truncate(text, width), width);
}

// "+----+-----+" line for a table with the given column widths.
string rule(const size_t* widths, int columns) {
    string line = "+";
    for (int i = 0; i < columns; ++i) {
        line += string(widths[i] + 2, '-') + "+";
    }
    return line;
}

// "| a | b |" line for a table with the given column widths.
string tableRow(const string* cells, const size_t* widths, int columns) {
    string line = "|";
    for (int i = 0; i < columns; ++i) {
        line += " " + cell(cells[i], widths[i]) + " |";
    }
    return line;
}

// Type name without the word "Parcel" ("Large Parcel" -> "Large") so table columns stay narrow.
string shortTypeName(ParcelType type) {
    string name = toDisplay(type);
    if (name.size() > 7 && name.compare(name.size() - 7, 7, " Parcel") == 0) {
        name.erase(name.size() - 7);
    }
    return name;
}

void printBoxRow(const string& label, const string& value) {
    cout << "| " << cell(label, LABEL_WIDTH) << ": " << cell(value, VALUE_WIDTH) << " |\n";
}

}  // namespace

void printRegistrationRecord(const Parcel& parcel) {
    const string border = "+" + string(BOX_INNER_WIDTH, '-') + "+";
    const string title = "PARCEL REGISTRATION RECORD";
    const size_t left = (BOX_INNER_WIDTH - title.size()) / 2;
    cout << border << "\n"
         << "|" << string(left, ' ') << title << string(BOX_INNER_WIDTH - left - title.size(), ' ') << "|\n"
         << border << "\n";
    printBoxRow("Parcel ID", parcel.parcelId);
    printBoxRow("Recipient", parcel.recipientId + " - " + parcel.recipientName);
    printBoxRow("Delivery Company", parcel.deliveryCompany);
    printBoxRow("Parcel Type", toDisplay(parcel.type));
    printBoxRow("Arrival", parcel.arrivalDateTime);
    printBoxRow("Status", toDisplay(parcel.status));
    printBoxRow("Registered at", parcel.lastUpdated);
    cout << border << "\n";
}

void printParcelTable(const ParcelList& list, int startIndex, int pageSize) {
    if (list.count == 0) {
        return;
    }
    const int first = startIndex < 0 ? 0 : startIndex;
    const int last = (first + pageSize < list.count) ? first + pageSize : list.count;   // one past the last row
    const size_t widths[] = {3, 9, 7, 14, 17, 16, 16, 20};
    const string header[] = {"#", "Parcel ID", "Rcpt ID", "Recipient Name", "Company", "Type", "Arrival", "Status"};
    cout << rule(widths, 8) << "\n" << tableRow(header, widths, 8) << "\n" << rule(widths, 8) << "\n";
    for (int i = first; i < last; ++i) {
        const Parcel* p = list.at(i);
        const string type = shortTypeName(p->type);
        const string arrival = shortArrival(p->arrivalDateTime);
        const string row[] = {to_string(i + 1), p->parcelId, p->recipientId, p->recipientName,
                              p->deliveryCompany, type, arrival, toDisplay(p->status)};
        cout << tableRow(row, widths, 8) << "\n";
    }
    cout << rule(widths, 8) << "\n"
         << "Showing " << (first + 1) << "-" << last << " of " << list.count << "\n";
}

void printParcelDetail(const Parcel& parcel) {
    cout << "Parcel ID        : " << parcel.parcelId << "\n"
         << "Recipient        : " << parcel.recipientId << " - " << parcel.recipientName << "\n"
         << "Delivery Company : " << parcel.deliveryCompany << "\n"
         << "Parcel Type      : " << toDisplay(parcel.type) << "\n"
         << "Arrival          : " << parcel.arrivalDateTime << "\n"
         << "Status           : " << toDisplay(parcel.status) << "\n"
         << "Route            : " << (parcel.route == Route::None ? "-" : toDisplay(parcel.route)) << "\n"
         << "Last updated     : " << parcel.lastUpdated << "\n"
         << "Remarks          : " << (parcel.remarks.empty() ? "-" : parcel.remarks) << "\n"
         << "Allowed next statuses: " << allowedTargetsText(parcel.status) << "\n";
}

void printEmptyResult(const string& what) {
    printInfo("No parcels found for " + what + ".");
}

void printSortProposal(const Parcel& parcel, Route suggested) {
    cout << "Next incoming parcel (first in the queue):\n"
         << "  Parcel ID       : " << parcel.parcelId << "\n"
         << "  Recipient       : " << parcel.recipientId << " - " << parcel.recipientName << "\n"
         << "  Parcel Type     : " << toDisplay(parcel.type) << "\n"
         << "  Arrival         : " << parcel.arrivalDateTime << "\n"
         << "  Suggested route : " << describeRoute(suggested) << "\n"
         << "  Priority level  : " << priorityLabel(priorityLevel(parcel)) << "\n";
}

void printStatusChange(const string& message) {
    const string border = "+" + string(message.size() + 2, '-') + "+";
    cout << border << "\n| " << message << " |\n" << border << "\n";
}

void printSelectedForProcessing(const Parcel& parcel) {
    const string border = "+" + string(BOX_INNER_WIDTH, '-') + "+";
    const string title = "PARCEL SELECTED FOR PROCESSING";
    const size_t left = (BOX_INNER_WIDTH - title.size()) / 2;
    cout << border << "\n"
         << "|" << string(left, ' ') << title << string(BOX_INNER_WIDTH - left - title.size(), ' ') << "|\n"
         << border << "\n";
    printBoxRow("Parcel ID", parcel.parcelId);
    printBoxRow("Recipient", parcel.recipientId + " - " + parcel.recipientName);
    printBoxRow("Parcel Type", toDisplay(parcel.type));
    printBoxRow("Route", toDisplay(parcel.route));
    printBoxRow("Priority", priorityLabel(priorityLevel(parcel)));
    printBoxRow("Status", toDisplay(parcel.status));
    cout << border << "\n";
}

void printPendingList(const ParcelList& pending) {
    const size_t widths[] = {3, 9, 14, 16, 16, 22, 16};
    const string header[] = {"#", "Parcel ID", "Recipient Name", "Type", "Arrival", "Priority", "Route"};
    cout << "PENDING PARCELS (in processing order)\n" << rule(widths, 7) << "\n"
         << tableRow(header, widths, 7) << "\n" << rule(widths, 7) << "\n";
    for (int i = 0; i < pending.count; ++i) {
        const Parcel* p = pending.at(i);
        const string arrival = shortArrival(p->arrivalDateTime);
        const string row[] = {to_string(i + 1), p->parcelId, p->recipientName, shortTypeName(p->type), arrival,
                              priorityLabel(priorityLevel(*p)), toDisplay(p->route)};
        cout << tableRow(row, widths, 7) << "\n";
    }
    cout << rule(widths, 7) << "\n";
}

void printArchiveTable(const ArchiveEntry* entries, int count) {
    const size_t widths[] = {3, 9, 12, 20, 40};
    const string header[] = {"#", "Parcel ID", "Final status", "Recorded at", "Note"};
    cout << "COMPLETED / RETURNED / MISSING / CANCELLED RECORDS (most recent first)\n" << rule(widths, 5) << "\n"
         << tableRow(header, widths, 5) << "\n" << rule(widths, 5) << "\n";
    for (int i = 0; i < count; ++i) {
        const string row[] = {to_string(i + 1), entries[i].parcelId, toDisplay(entries[i].finalStatus),
                              entries[i].timestamp, entries[i].note.empty() ? "-" : entries[i].note};
        cout << tableRow(row, widths, 5) << "\n";
    }
    cout << rule(widths, 5) << "\n";
}

void printStatusSummary(const int counts[PARCEL_STATUS_COUNT], int total) {
    const size_t widths[] = {22, 7};
    const string header[] = {"Status", "Parcels"};
    cout << "PARCELS BY STATUS\n" << rule(widths, 2) << "\n" << tableRow(header, widths, 2) << "\n"
         << rule(widths, 2) << "\n";
    for (int i = 0; i < PARCEL_STATUS_COUNT; ++i) {
        const string row[] = {toDisplay(static_cast<ParcelStatus>(i)), to_string(counts[i])};
        cout << tableRow(row, widths, 2) << "\n";
    }
    const string totalRow[] = {"Total", to_string(total)};
    cout << rule(widths, 2) << "\n" << tableRow(totalRow, widths, 2) << "\n" << rule(widths, 2) << "\n";
}

void printRecentRegistrations(const ParcelList& recent) {
    if (recent.count == 0) {
        printInfo("No parcels have been registered yet.");
        return;
    }
    const size_t widths[] = {3, 10, 28, 18, 20};
    const string header[] = {"#", "Parcel ID", "Recipient", "Company", "Arrival"};
    cout << "RECENT REGISTRATIONS (newest first)\n" << rule(widths, 5) << "\n"
         << tableRow(header, widths, 5) << "\n" << rule(widths, 5) << "\n";
    for (int i = 0; i < recent.count; ++i) {
        const Parcel* p = recent.at(recent.count - 1 - i);   // the list is oldest first, so walk it backwards
        const string row[] = {to_string(i + 1), p->parcelId, p->recipientId + " " + p->recipientName,
                              p->deliveryCompany, p->arrivalDateTime};
        cout << tableRow(row, widths, 5) << "\n";
    }
    cout << rule(widths, 5) << "\n";
}

void printRecipientTable(const RecipientDirectory& directory) {
    if (directory.size() == 0) {
        printInfo("The recipient directory is empty.");
        return;
    }
    const size_t widths[] = {10, 22, 13, 10, 30};
    const string header[] = {"ID", "Name", "Student/Staff", "Type", "Email"};
    cout << "RECIPIENT DIRECTORY (" << directory.size() << " recipients)\n" << rule(widths, 5) << "\n"
         << tableRow(header, widths, 5) << "\n" << rule(widths, 5) << "\n";
    directory.forEach([&](const RecipientRecord& r) {
        const string row[] = {r.recipientId, r.recipientName, r.studentOrStaffId, r.recipientType, r.contactEmail};
        cout << tableRow(row, widths, 5) << "\n";
    });
    cout << rule(widths, 5) << "\n";
}

void printRecipientDetail(const RecipientRecord& record) {
    cout << "Recipient ID     : " << record.recipientId << "\n"
         << "Name             : " << record.recipientName << "\n"
         << "Student/Staff ID : " << record.studentOrStaffId << "\n"
         << "Type             : " << record.recipientType << "\n"
         << "Email            : " << record.contactEmail << "\n";
}

void printLoadReport(const string& what, const LoadReport& report, int maxWarnings) {
    printInfo(what + ": " + to_string(report.loaded) + " loaded, " + to_string(report.skipped) + " skipped (" +
              to_string(report.rowsRead) + " rows read).");
    const int shown = report.warningCount < maxWarnings ? report.warningCount : maxWarnings;
    for (int i = 0; i < shown; ++i) {
        cout << "  ! " << report.warnings[i] << "\n";
    }
    const int hidden = report.warningCount - shown + report.moreWarnings;
    if (hidden > 0) {
        cout << "  ... and " << hidden << " more warning(s).\n";
    }
}

void printStructureStats(const StructureStats& s) {
    ostringstream load;
    load << fixed << setprecision(2) << s.loadFactor;
    const size_t widths[] = {26, 22, 26};
    const string header[] = {"Structure", "Measure", "Value"};
    const string rows[][3] = {
        {"Hash table (registry)", "parcels stored", to_string(s.registrySize)},
        {"Hash table (registry)", "buckets (prime)", to_string(s.buckets)},
        {"Hash table (registry)", "buckets in use", to_string(s.usedBuckets)},
        {"Hash table (registry)", "load factor", load.str()},
        {"Hash table (registry)", "longest chain", to_string(s.longestChain)},
        {"Linked queue (intake)", "parcels waiting", to_string(s.intakeSize)},
        {"Linked queue (intake)", "next to be sorted", s.intakeFrontId.empty() ? "-" : s.intakeFrontId},
        {"Binary heap (pending)", "parcels pending", to_string(s.heapSize)},
        {"Binary heap (pending)", "most urgent", s.heapTopId.empty() ? "-" : s.heapTopId},
        {"Linked stack (records)", "records stored", to_string(s.stackDepth)},
        {"Linked stack (records)", "newest record", s.stackTopText.empty() ? "-" : s.stackTopText},
        {"Circular queue (recent)", "filled / capacity", to_string(s.recentCount) + " / " + to_string(s.recentCapacity)},
    };
    cout << "DATA-STRUCTURE STATISTICS\n" << rule(widths, 3) << "\n" << tableRow(header, widths, 3) << "\n"
         << rule(widths, 3) << "\n";
    for (const auto& row : rows) {
        cout << tableRow(row, widths, 3) << "\n";
    }
    cout << rule(widths, 3) << "\n";
}

void printError(const string& message) {
    cout << "[ERROR] ";
    for (size_t i = 0; i < message.size(); ++i) {
        cout << message[i];
        if (message[i] == '\n') {
            cout << "[ERROR] ";
        }
    }
    cout << "\n";
}

void printInfo(const string& message) {
    cout << "[INFO] " << message << "\n";
}

void printOk(const string& message) {
    cout << "[OK] " << message << "\n";
}

}  // namespace task1
