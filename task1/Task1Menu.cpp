// Task1Menu.cpp
// Purpose: the console menus of Task 1. All input goes through InputHelper and all printing through
// ParcelDisplay; the real work is done by ParcelService. Options of later phases show "Not implemented yet."
#include <iostream>

#include "Config.hpp"
#include "InputHelper.hpp"
#include "ParcelDisplay.hpp"
#include "ParcelService.hpp"
#include "ParcelSort.hpp"
#include "StringUtil.hpp"
#include "Task1Menu.hpp"
#include "Task1MenuMaintain.hpp"
#include "Task1MenuProcess.hpp"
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

// ---------------------------------------------------------------- maintain & locate (menu 2)

// Search text must not be blank (blank would match everything).
OpResult requireSearchText(const string& value) {
    return validateRequired("Search text", value);
}

// Shows a list PAGE_SIZE rows at a time. Short lists are shown at once without a prompt.
void showPaged(const ParcelList& list) {
    int start = 0;
    while (true) {
        printParcelTable(list, start, PAGE_SIZE);
        if (list.count <= PAGE_SIZE) {
            return;
        }
        string answer;
        if (!readLine("[N]ext  [P]revious  [Q]uit: ", answer) || equalsIgnoreCase(answer, "q")) {
            return;
        }
        if (equalsIgnoreCase(answer, "n")) {
            if (start + PAGE_SIZE < list.count) {
                start += PAGE_SIZE;
            } else {
                printInfo("This is the last page.");
            }
        } else if (equalsIgnoreCase(answer, "p")) {
            if (start > 0) {
                start -= PAGE_SIZE;
            } else {
                printInfo("This is the first page.");
            }
        } else {
            printInfo("Please enter N, P or Q.");
        }
    }
}

// Looks one parcel up by (already validated) ID and prints its details, or says it does not exist.
void viewParcel(const ParcelService& service, const string& id) {
    const string normalized = normalizeParcelId(id);
    const Parcel* parcel = service.findById(normalized);
    if (parcel == nullptr) {
        printInfo("No parcel found with ID " + normalized + ".");
    } else {
        printParcelDetail(*parcel);
    }
}

// After a list: lets staff open the details of one parcel (Enter skips).
void offerDetails(const ParcelService& service) {
    string id;
    if (!readLine("View details of one (enter Parcel ID, or Enter to skip): ", id) || id.empty()) {
        return;
    }
    const OpResult check = validateParcelId(id);
    if (check.ok) {
        viewParcel(service, id);
    } else {
        printError(check.message);
    }
}

// A result list: nothing found => friendly message; otherwise page through it and offer the details view.
// The registry keeps no order, so the results are sorted by arrival time (oldest first) before they are shown.
void showResults(const ParcelService& service, ParcelList list, const string& what) {
    if (list.count == 0) {
        printEmptyResult(what);
        return;
    }
    sortParcels(list, SortKey::Arrival, true);
    showPaged(list);
    offerDetails(service);
}

// Sort key and direction for "list all". Returns false if staff cancel.
bool askSortKey(SortKey& key, bool& ascending) {
    cout << "Sort by:\n  1. Arrival time\n  2. Parcel ID\n  3. Recipient name\n  4. Delivery company\n"
         << "  5. Status\n  0. Cancel\n";
    int choice = 0;
    if (!readMenuChoice("Sort key [0-5]: ", 0, 5, choice) || choice == 0) {
        return false;
    }
    key = static_cast<SortKey>(choice - 1);   // SortKey is declared in the same order as the menu
    cout << "  1. Ascending\n  2. Descending\n";
    if (!readMenuChoice("Direction [1-2]: ", 1, 2, choice)) {
        return false;
    }
    ascending = (choice == 1);
    return true;
}

bool askStatus(ParcelStatus& status) {
    for (int i = 0; i < PARCEL_STATUS_COUNT; ++i) {
        cout << "  " << (i + 1) << ". " << toDisplay(static_cast<ParcelStatus>(i)) << "\n";
    }
    cout << "  0. Cancel\n";
    int choice = 0;
    if (!readMenuChoice("Status [0-" + to_string(PARCEL_STATUS_COUNT) + "]: ", 0, PARCEL_STATUS_COUNT, choice) ||
        choice == 0) {
        return false;
    }
    status = static_cast<ParcelStatus>(choice - 1);
    return true;
}

void listAllFlow(ParcelService& service) {
    SortKey key = SortKey::Arrival;
    bool ascending = true;
    if (!askSortKey(key, ascending)) {
        return;
    }
    ParcelList list = service.listAll();
    sortParcels(list, key, ascending);
    showPaged(list);
    offerDetails(service);
}

void viewByIdFlow(const ParcelService& service) {
    string id;
    if (readValidated("Parcel ID (x = cancel): ", validateParcelId, id, true)) {
        viewParcel(service, id);
    }
}

void searchByRecipientFlow(const ParcelService& service) {
    string id;
    if (readValidated("Recipient ID (x = cancel): ", validateRecipientId, id, true)) {
        id = normalizeRecipientId(id);
        showResults(service, service.searchByRecipientId(id), "recipient " + id);
    }
}

void searchByNameFlow(const ParcelService& service) {
    string text;
    if (readValidated("Name or part of a name (x = cancel): ", requireSearchText, text, true)) {
        showResults(service, service.searchByNameContains(text), "a name containing '" + text + "'");
    }
}

void searchByCompanyFlow(const ParcelService& service) {
    string company;
    if (askCompany(company)) {
        showResults(service, service.searchByCompany(company), "company " + company);
    }
}

void filterByStatusFlow(const ParcelService& service) {
    ParcelStatus status = ParcelStatus::Received;
    if (askStatus(status)) {
        showResults(service, service.filterByStatus(status), "status " + toDisplay(status));
    }
}

void runLocateMenu(ParcelService& service) {
    while (true) {
        printHeader("MAINTAIN & LOCATE PARCELS");
        cout << "1. List all parcels (sorted, paged)\n2. View a parcel by Parcel ID\n3. Search by Recipient ID\n"
             << "4. Search by recipient name\n5. Search by delivery company\n6. Filter by status\n"
             << "7. Recent registrations\n0. Back\n";
        int choice = 0;
        if (!readMenuChoice("Choice: ", 0, 7, choice) || choice == 0) {
            return;
        }
        if (choice == 7) {
            printRecentRegistrations(service.recentRegistrations());   // prints its own message when empty
        } else if (service.totalParcels() == 0) {
            printInfo("No parcels have been registered yet.");         // R5: empty collection
        } else if (choice == 1) {
            listAllFlow(service);
        } else if (choice == 2) {
            viewByIdFlow(service);
        } else if (choice == 3) {
            searchByRecipientFlow(service);
        } else if (choice == 4) {
            searchByNameFlow(service);
        } else if (choice == 5) {
            searchByCompanyFlow(service);
        } else {
            filterByStatusFlow(service);
        }
    }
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
        } else if (choice == 2) {
            runLocateMenu(service);
        } else if (choice == 3) {
            runProcessMenu(service);
        } else if (choice == 4) {
            runMaintainMenu(service);
        } else if (choice == 5) {
            runReportsMenu(service);
        } else if (choice == 6) {
            runDataMenu(service);
        } else {
            printInfo("Not implemented yet.");
        }
    }
}

}  // namespace task1
