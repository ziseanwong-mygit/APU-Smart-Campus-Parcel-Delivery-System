// ParcelDisplay.cpp
// Purpose: implementation of the console output helpers (see ParcelDisplay.hpp).
#include "ParcelDisplay.hpp"

#include <iostream>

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
