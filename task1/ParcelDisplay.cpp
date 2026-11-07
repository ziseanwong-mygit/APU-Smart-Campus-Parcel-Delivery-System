// ParcelDisplay.cpp
// Purpose: implementation of the console output helpers (see ParcelDisplay.hpp).
#include "ParcelDisplay.hpp"

#include <iostream>

#include "StatusRules.hpp"
#include "StringUtil.hpp"
using namespace std;

namespace task1 {

namespace {

// The receipt box is 50 characters wide: "| " + 16-wide label + ": " + 28-wide value + " |".
constexpr size_t BOX_INNER_WIDTH = 48;
constexpr size_t LABEL_WIDTH = 16;
constexpr size_t VALUE_WIDTH = 28;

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
        string type = toDisplay(p->type);
        if (type.size() > 7 && type.compare(type.size() - 7, 7, " Parcel") == 0) {
            type.erase(type.size() - 7);   // "Large Parcel" -> "Large" keeps the column narrow
        }
        // "2026-11-06T09:15:00Z" is shown as "2026-11-06 09:15" (the seconds are rarely useful on screen)
        const string& full = p->arrivalDateTime;
        const string arrival = full.size() >= 16 ? full.substr(0, 10) + " " + full.substr(11, 5) : full;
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

}  // namespace task1
