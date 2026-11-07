// Task5Menu.cpp
// Purpose: console input/output for Task 5. All tree logic lives in ParcelBST; this file only
// asks the user for data, calls the tree and prints the result message.
#include <iostream>
#include <string>

#include "Task5Menu.hpp"
using namespace std;

namespace {

string readLine(const string& prompt) {
    string line;
    cout << prompt;
    getline(cin, line);
    return line;
}

// Numbered pick list (up to 2 digits). Returns "" for a blank or invalid choice.
string pickFrom(const string& title, const char* const list[], int n) {
    cout << title << endl;
    for (int i = 0; i < n; i++) cout << "  " << (i + 1) << ". " << list[i] << endl;
    string input = readLine("Choice: ");
    if (input.empty() || input.size() > 2) return "";
    int number = 0;
    for (size_t i = 0; i < input.size(); i++) {
        if (!isDigitChar(input[i])) return "";
        number = number * 10 + (input[i] - '0');
    }
    return (number >= 1 && number <= n) ? list[number - 1] : "";
}

// Reads one parcel from the keyboard. The service type is not asked: it belongs to Task 2.
Parcel readParcel() {
    Parcel p;
    p.parcelID = readLine("Parcel ID (P000000AA): ");
    p.recipientID = readLine("Recipient ID (R000000): ");
    p.recipientName = readLine("Recipient Name: ");
    p.deliveryCompany = readLine("Delivery Company: ");
    p.parcelType = pickFrom("Parcel Type / Category:", PARCEL_TYPES, PARCEL_TYPE_COUNT);
    p.arrivalDateTime = readLine("Arrival (2025-01-04T10:00:00Z): ");
    p.status = pickFrom("Parcel Status:", PARCEL_STATUSES, STATUS_COUNT);
    p.serviceType = NO_SERVICE;
    return p;
}

void loadSample(ParcelBST& tree) {
    const Parcel samples[] = {
        {"P000005AA", "R000001", "Lim Shu Ye",   "DHL",      "Standard Parcel",         NO_SERVICE, "2025-01-04T10:00:00Z", "Received"},
        {"P000002AB", "R000002", "Ker Jong",     "J&T",      "Fragile Parcel",          NO_SERVICE, "2025-01-04T10:05:00Z", "Pending"},
        {"P000008AC", "R000003", "Sean Tan",     "FedEx",    "Document",                NO_SERVICE, "2025-01-04T10:10:00Z", "Received"},
        {"P000001AD", "R000004", "Shu Zinn",     "DHL",      "Large Parcel",            NO_SERVICE, "2025-01-04T10:15:00Z", "Processing"},
        {"P000003AE", "R000005", "Amy Chan",     "Pos Laju", "Standard Parcel",         NO_SERVICE, "2025-01-04T10:20:00Z", "Received"},
        {"P000007AF", "R000006", "Brian Nelson", "DHL",      "Special-Handling Parcel", NO_SERVICE, "2025-01-04T10:25:00Z", "Pending"},
        {"P000009AG", "R000007", "Amina Abu",    "J&T",      "Document",                NO_SERVICE, "2025-01-04T10:30:00Z", "Received"},
    };
    for (size_t i = 0; i < sizeof(samples) / sizeof(samples[0]); i++) {
        string msg;
        tree.insert(samples[i], msg);
    }
    cout << "Sample parcels loaded (" << tree.size() << " records)." << endl;
}

void printMenu(const ParcelBST& tree) {
    cout << "\n--- Parcel Category Organisation (" << (tree.isBalancedMode() ? "AVL" : "BST") << ") ---\n"
         << "1. Insert parcel\n2. Search parcel\n3. Update parcel\n4. Delete parcel\n"
         << "5. Display inorder (sorted by Parcel ID)\n6. Display preorder\n"
         << "7. Display postorder\n8. Display level-order\n9. Show tree structure\n"
         << "10. Show category summary\n11. Display one category\n"
         << "12. Load sample data\n13. Save to file\n14. Load from file\n0. Exit" << endl;
}

}  // namespace

void runTask5Menu(ParcelBST& tree) {
    int choice = -1;
    while (choice != 0) {
        printMenu(tree);
        string input = readLine("Select: ");
        if (cin.eof()) {
            cout << "\n(end of input) Exiting Task 5." << endl;
            return;
        }
        bool numeric = !input.empty() && input.size() <= 2;
        for (size_t i = 0; i < input.size(); i++) if (!isDigitChar(input[i])) numeric = false;
        choice = numeric ? stoi(input) : -1;

        string msg;
        switch (choice) {
        case 1: {
            Parcel p = readParcel();
            bool ok = tree.insert(p, msg);
            cout << (ok ? "[OK] " : "[ERROR] ") << msg << endl;
            if (ok) tree.displayParcel(p);
            break;
        }
        case 2: {
            string id = readLine("Parcel ID to search: ");
            if (!isValidParcelID(id)) { cout << "[ERROR] Invalid Parcel ID (expected P000000AA)." << endl; break; }
            const Parcel* found = tree.search(id);
            if (found) { cout << "[FOUND]" << endl; tree.displayParcel(*found); }
            else cout << "[NOT FOUND] Parcel " << id << " does not exist." << endl;
            break;
        }
        case 3: {
            string id = readLine("Parcel ID to update: ");
            if (tree.isEmpty()) { cout << "[ERROR] Cannot update: the parcel structure is empty." << endl; break; }
            const Parcel* found = tree.search(id);
            if (!found) { cout << "[ERROR] Cannot update: Parcel " << id << " does not exist." << endl; break; }
            cout << "Enter new details (Parcel ID may be changed):" << endl;
            Parcel p = readParcel();
            p.serviceType = found->serviceType;     // service type is owned by Task 2
            bool ok = tree.update(id, p, msg);
            cout << (ok ? "[OK] " : "[ERROR] ") << msg << endl;
            break;
        }
        case 4: {
            string id = readLine("Parcel ID to delete: ");
            bool ok = tree.remove(id, msg);
            cout << (ok ? "[OK] " : "[ERROR] ") << msg << endl;
            break;
        }
        case 5:  tree.displayInorder(); break;
        case 6:  tree.displayPreorder(); break;
        case 7:  tree.displayPostorder(); break;
        case 8:  tree.displayLevelOrder(); break;
        case 9:  tree.displayStructure(); break;
        case 10: tree.displayCategorySummary(); break;
        case 11: {
            string type = pickFrom("Category:", PARCEL_TYPES, PARCEL_TYPE_COUNT);
            if (type.empty()) cout << "[ERROR] Invalid category." << endl;
            else tree.displayInorder(type);
            break;
        }
        case 12: loadSample(tree); break;
        case 13: {
            bool ok = tree.saveToFile(readLine("File name (e.g. parcels.csv): "), msg);
            cout << (ok ? "[OK] " : "[ERROR] ") << msg << endl;
            break;
        }
        case 14: {
            bool ok = tree.loadFromFile(readLine("File name (e.g. data/task5_sample_parcels.csv): "), msg);
            cout << (ok ? "[OK] " : "[ERROR] ") << msg << endl;
            break;
        }
        case 0:  cout << "Exiting Task 5." << endl; break;
        default: cout << "[ERROR] Invalid menu choice." << endl;
        }
    }
}
