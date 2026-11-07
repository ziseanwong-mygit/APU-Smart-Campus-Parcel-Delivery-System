// Task1Menu.cpp
// Purpose: the console menus of Task 1. All input goes through InputHelper and all printing through
// ParcelDisplay; the real work is done by ParcelService. Options of later phases show "Not implemented yet."
#include <iostream>

#include "Config.hpp"
#include "InputHelper.hpp"
#include "ParcelDisplay.hpp"
#include "ParcelService.hpp"
#include "StringUtil.hpp"
#include "Task1Menu.hpp"
#include "Validator.hpp"
using namespace std;

namespace task1 {

namespace {

// ---------------------------------------------------------------- registration (menu 1)

// readValidated needs a validator that accepts blank input for "Enter = automatic" fields.
OpResult optionalParcelId(const string& value) {
    return isBlank(value) ? OpResult::success() : validateParcelId(value);
}

OpResult optionalArrival(const string& value) {
    return isBlank(value) ? OpResult::success() : validateArrival(value);
}

// Delivery company: a numbered list of the known companies plus "Other (type name)".
// Returns false if staff cancel (0, x or end of input).
bool askCompany(string& company) {
    const int other = KNOWN_COMPANY_COUNT + 1;
    for (int i = 0; i < KNOWN_COMPANY_COUNT; ++i) {
        cout << "  " << (i + 1) << ". " << KNOWN_COMPANIES[i] << "\n";
    }
    cout << "  " << other << ". Other (type name)\n  0. Cancel\n";
    int choice = 0;
    if (!readMenuChoice("Delivery company [0-" + to_string(other) + "]: ", 0, other, choice) || choice == 0) {
        return false;
    }
    if (choice < other) {
        company = KNOWN_COMPANIES[choice - 1];
        return true;
    }
    return readValidated("Company name (x = cancel): ", validateCompany, company, true);
}

// Parcel type: numbered 1-5. Returns false if staff cancel.
bool askType(ParcelType& type) {
    for (int i = 0; i < PARCEL_TYPE_COUNT; ++i) {
        cout << "  " << (i + 1) << ". " << toDisplay(static_cast<ParcelType>(i)) << "\n";
    }
    cout << "  0. Cancel\n";
    int choice = 0;
    if (!readMenuChoice("Parcel type [0-" + to_string(PARCEL_TYPE_COUNT) + "]: ", 0, PARCEL_TYPE_COUNT, choice) ||
        choice == 0) {
        return false;
    }
    type = static_cast<ParcelType>(choice - 1);
    return true;
}

// Asks for every field in turn. Each text field is checked straight away (readValidated), so staff fix
// one field without retyping the others. Returns false if staff cancel at any prompt.
bool askNewParcel(NewParcelInput& input) {
    return readValidated("Parcel ID (Enter = auto-generate, x = cancel): ", optionalParcelId, input.parcelId, true) &&
           readValidated("Recipient ID (x = cancel): ", validateRecipientId, input.recipientId, true) &&
           readValidated("Recipient name (x = cancel): ", validateRecipientName, input.recipientName, true) &&
           askCompany(input.deliveryCompany) &&
           askType(input.type) &&
           readValidated("Arrival date/time (Enter = now, x = cancel; e.g. 2026-11-06 09:15): ", optionalArrival,
                         input.arrivalDateTime, true);
}

// One registration. Returns false when staff cancelled (or input ended), true otherwise.
bool registerOneParcel(ParcelService& service) {
    NewParcelInput input;
    if (!askNewParcel(input)) {
        printInfo("Registration cancelled. Nothing was created.");
        return false;
    }
    const Parcel* created = nullptr;
    const OpResult result = service.registerParcel(input, created);
    if (!result.ok) {
        printError(result.message);   // the service lists every problem it found
        return true;
    }
    printRegistrationRecord(*created);
    return true;
}

void runRegistration(ParcelService& service) {
    printHeader("REGISTER A NEW PARCEL");
    if (!service.hasRecipientDirectory()) {
        printInfo("No recipient directory is loaded: recipients are only checked for consistency.");
    }
    bool another = true;
    while (another) {
        if (!registerOneParcel(service)) {
            break;
        }
        if (!confirm("Register another parcel?", another)) {
            another = false;
        }
    }
    printRecentRegistrations(service.recentRegistrations());
}

// ---------------------------------------------------------------- data & tools (menu 6)

// Adds a recipient to the directory and saves the directory file. Blank is allowed for the three
// extra columns, which Task 1 does not use for any rule.
void addRecipientFlow(ParcelService& service) {
    RecipientRecord record;
    if (!readValidated("Recipient ID (x = cancel): ", validateRecipientId, record.recipientId, true) ||
        !readValidated("Recipient name (x = cancel): ", validateRecipientName, record.recipientName, true) ||
        !readLine("Student/staff ID (may be blank): ", record.studentOrStaffId) ||
        !readLine("Recipient type, e.g. Student or Staff (may be blank): ", record.recipientType) ||
        !readLine("Contact email (may be blank): ", record.contactEmail)) {
        printInfo("Cancelled. Nothing was added.");
        return;
    }
    OpResult result = service.addRecipient(record);
    if (result.ok) {
        result = service.saveRecipients(RECIPIENT_FILE_PATH);   // keep the file in step with the list
    }
    if (result.ok) {
        printInfo("Recipient added and saved.");
    } else {
        printError(result.message);
    }
}

void findRecipientFlow(const ParcelService& service) {
    string id;
    if (!readValidated("Recipient ID (x = cancel): ", validateRecipientId, id, true)) {
        return;
    }
    const RecipientRecord* record = service.findRecipient(normalizeRecipientId(id));
    if (record == nullptr) {
        printInfo("No recipient found with ID " + normalizeRecipientId(id) + ".");
    } else {
        printRecipientDetail(*record);
    }
}

void runRecipientMenu(ParcelService& service) {
    while (true) {
        printHeader("RECIPIENT DIRECTORY");
        cout << "1. List all recipients\n2. Find a recipient by ID\n3. Add a recipient\n0. Back\n";
        int choice = 0;
        if (!readMenuChoice("Choice: ", 0, 3, choice) || choice == 0) {
            return;
        }
        if (choice == 1) {
            printRecipientTable(service.recipientDirectory());
        } else if (choice == 2) {
            findRecipientFlow(service);
        } else {
            addRecipientFlow(service);
        }
    }
}

void runDataMenu(ParcelService& service) {
    while (true) {
        printHeader("DATA & TOOLS");
        cout << "1. Save now\n2. Reload from file\n3. Load sample data (built-in, for development)\n"
             << "4. Run self-tests\n5. Quick demo\n6. Import workbook CSV\n7. Recipient directory\n0. Back\n";
        int choice = 0;
        if (!readMenuChoice("Choice: ", 0, 7, choice) || choice == 0) {
            return;
        }
        if (choice == 3) {
            const int registered = service.loadBuiltInSamples();
            printInfo("Registered " + to_string(registered) + " built-in sample parcels.");
        } else if (choice == 7) {
            runRecipientMenu(service);
        } else {
            printInfo("Not implemented yet.");
        }
    }
}

// ---------------------------------------------------------------- main menu

void printMainMenu() {
    printHeader("TASK 1: PARCEL INTAKE, SORTING & PROCESSING");
    cout << "1. Register a new parcel\n"
         << "2. Maintain & locate parcels\n"
         << "3. Sort & process incoming\n"
         << "4. Update / remove parcels\n"
         << "5. Reports & records\n"
         << "6. Data & tools\n"
         << "0. Exit\n";
}

// Loads the recipient directory at startup and says what happened.
void loadRecipientDirectory(ParcelService& service) {
    int loaded = 0;
    int skipped = 0;
    const OpResult result = service.loadRecipients(RECIPIENT_FILE_PATH, loaded, skipped);
    if (!result.ok) {
        printError(result.message);
    } else if (!service.hasRecipientDirectory()) {
        printInfo(string("No recipient directory found (") + RECIPIENT_FILE_PATH +
                  "): recipients will only be checked for consistency.");
    } else {
        printInfo("Recipient directory loaded: " + to_string(loaded) + " recipients" +
                  (skipped > 0 ? ", " + to_string(skipped) + " rows skipped" : "") + ".");
    }
}

}  // namespace

void runMainMenu() {
    ParcelService service;
    loadRecipientDirectory(service);
    while (true) {
        printMainMenu();
        int choice = 0;
        if (!readMenuChoice("Choice: ", 0, 6, choice)) {
            cout << "\n(end of input) Exiting.\n";
            return;
        }
        if (choice == 0) {
            cout << "Goodbye.\n";
            return;
        }
        if (choice == 1) {
            runRegistration(service);
        } else if (choice == 6) {
            runDataMenu(service);
        } else {
            printInfo("Not implemented yet.");
        }
    }
}

}  // namespace task1
