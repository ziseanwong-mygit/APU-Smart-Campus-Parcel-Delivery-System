// Task5Menu.cpp
// Purpose: console input/output for Task 5. All tree logic lives in ParcelBST; this file only
// asks the user for data, calls the tree and prints the result message.
#include <iostream>
#include <string>

#include "Task5Menu.hpp"
using namespace std;

// Task 1 owns the parcel records, so Task 5 asks Task 1 first (implemented in main.cpp).
// Each returns false with the reason when Task 1 refuses; then nothing has changed. On success the parcel is
// filled in with what Task 1 actually stored, so the tree matches Task 1.
bool ownerInsertParcel(Parcel& p, string& message);
bool ownerUpdateParcel(const string& oldID, Parcel& p, string& message);
bool ownerDeleteParcel(const string& parcelID, string& message);

namespace {

string readLine(const string& prompt) {
    string line;
    cout << prompt;
    getline(cin, line);
    return line;
}

bool isSpaceChar(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

// Removes spaces and tabs at both ends.
string trimText(const string& s) {
    size_t first = 0, last = s.size();
    while (first < last && isSpaceChar(s[first])) first++;
    while (last > first && isSpaceChar(s[last - 1])) last--;
    return s.substr(first, last - first);
}

// Trims and squeezes every run of spaces to one space, the same normalisation Task 1 applies to names.
string collapseSpaces(const string& s) {
    string result;
    bool pendingSpace = false;
    for (size_t i = 0; i < s.size(); i++) {
        if (isSpaceChar(s[i])) { pendingSpace = !result.empty(); continue; }
        if (pendingSpace) { result += ' '; pendingSpace = false; }
        result += s[i];
    }
    return result;
}

char upperChar(char c) { return (c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c; }

string upperText(const string& s) {
    string result = s;
    for (size_t i = 0; i < result.size(); i++) result[i] = upperChar(result[i]);
    return result;
}

bool sameTextIgnoringCase(const string& a, const string& b) { return upperText(a) == upperText(b); }

// IDs are typed by staff, so " p1001 " is accepted as P1001.
string readId(const string& prompt) { return upperText(trimText(readLine(prompt))); }

// Numbered pick list (up to 2 digits). Returns "" for a blank or invalid choice.
string pickFrom(const string& title, const char* const list[], int n) {
    cout << title << endl;
    for (int i = 0; i < n; i++) cout << "  " << (i + 1) << ". " << list[i] << endl;
    string input = trimText(readLine("Choice: "));
    if (input.empty() || input.size() > 2) return "";
    int number = 0;
    for (size_t i = 0; i < input.size(); i++) {
        if (!isDigitChar(input[i])) return "";
        number = number * 10 + (input[i] - '0');
    }
    return (number >= 1 && number <= n) ? list[number - 1] : "";
}

// Reads one parcel from the keyboard. The status and service type are not asked: Tasks 1 and 2 own them.
Parcel readParcel(bool askId = true) {
    Parcel p;
    if (askId) p.parcelID = readId("Parcel ID (e.g. P1001): ");
    p.recipientID = readId("Recipient ID (e.g. REC001): ");
    p.recipientName = collapseSpaces(readLine("Recipient Name: "));
    p.deliveryCompany = collapseSpaces(readLine("Delivery Company: "));
    p.parcelType = pickFrom("Parcel Type / Category:", PARCEL_TYPES, PARCEL_TYPE_COUNT);
    p.arrivalDateTime = trimText(readLine("Arrival (e.g. 2026-11-06 09:00): "));
    p.serviceType = NO_SERVICE;
    return p;
}

// Category search input: a list number (1-5) or the category name in any letter case.
// Anything else is returned unchanged so the tree can report it as an invalid category.
string readCategory() {
    cout << "Categories:" << endl;
    for (int i = 0; i < PARCEL_TYPE_COUNT; i++) cout << "  " << (i + 1) << ". " << PARCEL_TYPES[i] << endl;
    string input = collapseSpaces(readLine("Category (number or name): "));
    bool digitsOnly = !input.empty() && input.size() <= 2;
    for (size_t i = 0; i < input.size(); i++) if (!isDigitChar(input[i])) digitsOnly = false;
    if (digitsOnly) {
        int number = stoi(input);
        if (number >= 1 && number <= PARCEL_TYPE_COUNT) return PARCEL_TYPES[number - 1];
        return input;
    }
    for (int i = 0; i < PARCEL_TYPE_COUNT; i++)
        if (sameTextIgnoringCase(input, PARCEL_TYPES[i])) return PARCEL_TYPES[i];
    return input;
}

void printMenu() {
    cout << "\n--- Parcel Category Organisation (AVL tree) ---\n"
         << "1. Insert parcel\n2. Search parcel\n3. Update parcel\n4. Delete parcel\n"
         << "5. Display all parcels\n6. Show tree structure\n"
         << "7. Search by category\n0. Exit" << endl;
}

}  // namespace

void runTask5Menu(ParcelBST& tree) {
    int choice = -1;
    while (choice != 0) {
        printMenu();
        string input = readLine("Select: ");
        if (cin.eof()) {
            cout << "\n(end of input) Exiting Task 5." << endl;
            return;
        }
        input = trimText(input);
        bool numeric = !input.empty() && input.size() <= 2;
        for (size_t i = 0; i < input.size(); i++) if (!isDigitChar(input[i])) numeric = false;
        choice = numeric ? stoi(input) : -1;

        string msg;
        switch (choice) {
        case 1: {
            // The status is not asked: Task 1 registers every new parcel as "Received".
            Parcel p = readParcel();
            p.status = "Received";
            string error = validateParcel(p);
            if (error.empty() && isFutureDateTime(p.arrivalDateTime))
                error = "Invalid Arrival Date/Time: it cannot be in the future.";
            if (!error.empty()) { cout << "[ERROR] " << error << endl; break; }
            if (tree.search(p.parcelID)) { cout << "[ERROR] Duplicate Parcel ID: " << p.parcelID << " already exists." << endl; break; }
            if (!ownerInsertParcel(p, msg)) { cout << "[ERROR] " << msg << endl; break; }
            bool ok = tree.insert(p, msg);
            cout << (ok ? "[OK] " : "[ERROR] ") << msg << " (registered in Task 1 as Received)" << endl;
            if (ok) tree.displayParcel(p);
            break;
        }
        case 2: {
            string id = readId("Parcel ID to search: ");
            if (!isValidParcelID(id)) { cout << "[ERROR] Invalid Parcel ID (expected P + 4 digits, e.g. P1001)." << endl; break; }
            if (tree.isEmpty()) { cout << "[ERROR] Cannot search: the parcel structure is empty." << endl; break; }
            const Parcel* found = tree.search(id);
            if (found) { cout << "[FOUND]" << endl; tree.displayParcel(*found); }
            else cout << "[NOT FOUND] Parcel " << id << " does not exist." << endl;
            break;
        }
        case 3: {
            string id = readId("Parcel ID to update: ");
            if (tree.isEmpty()) { cout << "[ERROR] Cannot update: the parcel structure is empty." << endl; break; }
            if (!isValidParcelID(id)) { cout << "[ERROR] Invalid Parcel ID (expected P + 4 digits, e.g. P1001)." << endl; break; }
            const Parcel* found = tree.search(id);
            if (!found) { cout << "[ERROR] Cannot update: Parcel " << id << " does not exist." << endl; break; }
            cout << "Enter new details (Parcel ID and status cannot be changed here):" << endl;
            Parcel p = readParcel(false);
            p.parcelID = id;
            p.status = found->status;               // status changes belong to Tasks 1-3
            p.serviceType = found->serviceType;     // service type is owned by Task 2
            string error = validateParcel(p);
            if (error.empty() && isFutureDateTime(p.arrivalDateTime))
                error = "Invalid Arrival Date/Time: it cannot be in the future.";
            if (!error.empty()) { cout << "[ERROR] " << error << endl; break; }
            if (!ownerUpdateParcel(id, p, msg)) { cout << "[ERROR] " << msg << endl; break; }
            bool ok = tree.update(id, p, msg);
            cout << (ok ? "[OK] " : "[ERROR] ") << msg << endl;
            break;
        }
        case 4: {
            string id = readId("Parcel ID to delete: ");
            if (tree.isEmpty()) { cout << "[ERROR] Cannot delete: the parcel structure is empty." << endl; break; }
            if (!isValidParcelID(id)) { cout << "[ERROR] Invalid Parcel ID (expected P + 4 digits, e.g. P1001)." << endl; break; }
            if (!tree.search(id)) { cout << "[ERROR] Cannot delete: Parcel " << id << " does not exist." << endl; break; }
            if (!ownerDeleteParcel(id, msg)) { cout << "[ERROR] " << msg << endl; break; }
            bool ok = tree.remove(id, msg);
            cout << (ok ? "[OK] " : "[ERROR] ") << msg << endl;
            break;
        }
        case 5:  tree.displayInorder(); break;
        case 6:  tree.displayStructure(); break;
        case 7: {
            string category = readCategory();
            int found = tree.searchByCategory(category, msg);
            cout << (found > 0 ? "[FOUND] " : (found == 0 ? "[NOT FOUND] " : "[ERROR] ")) << msg << endl;
            break;
        }
        case 0:  cout << "Exiting Task 5." << endl; break;
        default: cout << "[ERROR] Invalid menu choice." << endl;
        }
    }
}
