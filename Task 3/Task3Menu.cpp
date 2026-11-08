// Task3Menu.cpp
// Purpose: console screens for Task 3. Reads input, calls ResourceManager, prints the result.
#include "Task3Menu.hpp"

#include <iomanip>
#include <iostream>
using namespace std;

namespace task3 {

// ======================================================================
// Input helpers (getline based, so a wrong input never breaks cin)
// ======================================================================

// Reads one trimmed line. Returns false at end of input.
static bool readLine(const string& prompt, string& out) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) {
        return false;
    }
    out = trimText(line);
    return true;
}

// Reads a whole number between minValue and maxValue. Returns false at end of input.
static bool readNumber(const string& prompt, int minValue, int maxValue, int& out) {
    string line;
    while (readLine(prompt, line)) {
        bool allDigits = !line.empty() && line.size() <= 3;
        for (char c : line) {
            if (c < '0' || c > '9') allDigits = false;
        }
        if (allDigits) {
            int value = stoi(line);
            if (value >= minValue && value <= maxValue) {
                out = value;
                return true;
            }
        }
        cout << "  Please enter a number from " << minValue << " to " << maxValue << ".\n";
    }
    return false;
}

static void printResult(const OpResult& result) {
    cout << (result.ok ? "  [OK] " : "  [ERROR] ") << result.message << "\n";
}

static void printLine() {
    cout << string(96, '-') << "\n";
}

// ---- choose an enum value from a small numbered list ----

static bool chooseResourceType(ResourceType& out) {
    cout << "  1. Collection Counter\n  2. Delivery Desk\n"
         << "  3. Special-Handling Counter\n  4. Delivery Personnel\n";
    int choice = 0;
    if (!readNumber("  Resource type: ", 1, 4, choice)) return false;
    out = static_cast<ResourceType>(choice - 1);
    return true;
}

static bool chooseServiceType(ServiceType& out) {
    cout << "  1. Recipient Collection  -> Collection Counter\n"
         << "  2. Campus Delivery       -> Delivery Personnel\n"
         << "  3. Special Handling      -> Special-Handling Counter\n"
         << "  4. Return to Sender      -> Delivery Desk\n"
         << "  5. Re-delivery           -> Delivery Personnel\n";
    int choice = 0;
    if (!readNumber("  Service type: ", 1, 5, choice)) return false;
    out = static_cast<ServiceType>(choice - 1);
    return true;
}

static bool chooseNewStatus(ResourceStatus& out) {
    cout << "  1. Available\n  2. Occupied\n  3. Unavailable\n  4. Maintenance\n";
    int choice = 0;
    if (!readNumber("  New status: ", 1, 4, choice)) return false;
    out = static_cast<ResourceStatus>(choice - 1);
    return true;
}

static bool readResourceId(string& out) {
    if (!readLine("  Resource ID (e.g. CC01): ", out)) return false;
    out = toUpperText(out);
    return true;
}

// Reads the parcel ID and the optional request ID of a job.
static bool readJob(string& parcelId, string& requestId) {
    if (!readLine("  Parcel ID (e.g. P000123AB): ", parcelId)) return false;
    parcelId = toUpperText(parcelId);
    if (!readLine("  Service Request ID (press Enter if none): ", requestId)) return false;
    requestId = toUpperText(requestId);
    return true;
}

// ======================================================================
// Screens
// ======================================================================

// Shows one resource as a table row.
static void printResourceRow(int position, const Resource& r) {
    string job = "-";
    if (r.status == ResourceStatus::Occupied) {
        job = r.currentParcelId;
        if (!r.currentRequestId.empty()) job += " / " + r.currentRequestId;
    }
    cout << left << setw(5) << position
         << setw(6) << r.resourceId
         << setw(26) << toText(r.type)
         << setw(30) << r.location
         << setw(13) << toText(r.status)
         << setw(22) << job
         << r.transactionsHandled << "\n";
}

// Expected output: resource list + current resource status.
static void showAllResources(const ResourceManager& manager) {
    const ResourceCircularQueue& queue = manager.getQueue();
    cout << "\n=== RESOURCE LIST (in round-robin order, front first) ===\n";
    if (queue.isEmpty()) {
        cout << "  No resources registered yet.\n";
        return;
    }
    printLine();
    cout << left << setw(5) << "Pos" << setw(6) << "ID" << setw(26) << "Type" << setw(30) << "Location"
         << setw(13) << "Status" << setw(22) << "Parcel / Request" << "Done\n";
    printLine();
    for (int i = 0; i < queue.size(); i++) {
        printResourceRow(i, *queue.at(i));
    }
    printLine();
    cout << "  Available: " << manager.countByStatus(ResourceStatus::Available)
         << " | Occupied: " << manager.countByStatus(ResourceStatus::Occupied)
         << " | Unavailable: " << manager.countByStatus(ResourceStatus::Unavailable)
         << " | Maintenance: " << manager.countByStatus(ResourceStatus::Maintenance) << "\n";
    cout << "  Circular queue: size " << queue.size() << "/" << MAX_RESOURCES
         << ", front index " << queue.frontIndex() << ", rear index " << queue.rearIndex() << "\n";
}

static void registerScreen(ResourceManager& manager) {
    cout << "\n=== REGISTER NEW RESOURCE ===\n";
    ResourceType type;
    if (!chooseResourceType(type)) return;
    string location;
    string hint = (type == ResourceType::DeliveryPersonnel) ? " (Enter = mobile)" : "";
    if (!readLine("  Location" + hint + ": ", location)) return;
    printResult(manager.registerResource(type, location));
}

static void autoAssignScreen(ResourceManager& manager) {
    cout << "\n=== AUTO-ASSIGN PARCEL / REQUEST (round-robin) ===\n";
    string parcelId, requestId;
    if (!readJob(parcelId, requestId)) return;
    ServiceType service;
    if (!chooseServiceType(service)) return;
    printResult(manager.assignAutomatic(parcelId, requestId, service));
}

static void chosenAssignScreen(ResourceManager& manager) {
    cout << "\n=== ASSIGN TO A CHOSEN RESOURCE ===\n";
    showAllResources(manager);
    string resourceId, parcelId, requestId;
    if (!readResourceId(resourceId)) return;
    if (!readJob(parcelId, requestId)) return;
    ServiceType service;
    if (!chooseServiceType(service)) return;
    printResult(manager.assignToChosen(resourceId, parcelId, requestId, service));
}

static void releaseScreen(ResourceManager& manager) {
    cout << "\n=== RELEASE RESOURCE (job finished) ===\n";
    string resourceId;
    if (!readResourceId(resourceId)) return;
    printResult(manager.releaseResource(resourceId));
}

static void statusScreen(ResourceManager& manager) {
    cout << "\n=== UPDATE RESOURCE STATUS ===\n";
    string resourceId;
    if (!readResourceId(resourceId)) return;
    ResourceStatus newStatus;
    if (!chooseNewStatus(newStatus)) return;
    printResult(manager.updateStatus(resourceId, newStatus));
}

static void searchScreen(ResourceManager& manager) {
    cout << "\n=== SEARCH ===\n  1. By Resource ID\n  2. Which resource is handling a parcel?\n";
    int choice = 0;
    if (!readNumber("  Choice: ", 1, 2, choice)) return;

    Resource* found = nullptr;
    string key;
    if (choice == 1) {
        if (!readResourceId(key)) return;
        found = manager.findById(key);
        if (found == nullptr) {
            printResult({false, "Invalid Resource ID: " + key + " does not exist."});
            return;
        }
    } else {
        if (!readLine("  Parcel ID: ", key)) return;
        key = toUpperText(key);
        found = manager.findByParcel(key);
        if (found == nullptr) {
            printResult({false, "Parcel " + key + " is not assigned to any resource right now."});
            return;
        }
    }
    cout << "  Resource ID   : " << found->resourceId << "\n"
         << "  Type          : " << toText(found->type) << "\n"
         << "  Location      : " << found->location << "\n"
         << "  Status        : " << toText(found->status) << "\n"
         << "  Current Parcel: " << (found->currentParcelId.empty() ? "-" : found->currentParcelId) << "\n"
         << "  Current Req.  : " << (found->currentRequestId.empty() ? "-" : found->currentRequestId) << "\n";
    if (found->status == ResourceStatus::Occupied) {
        cout << "  Service       : " << toText(found->currentService) << "\n";
    }
    cout << "  Transactions  : " << found->transactionsHandled << "\n";
}

static void locationScreen(ResourceManager& manager) {
    cout << "\n=== EDIT RESOURCE LOCATION ===\n";
    string resourceId, location;
    if (!readResourceId(resourceId)) return;
    if (!readLine("  New location: ", location)) return;
    printResult(manager.updateLocation(resourceId, location));
}

static void removeScreen(ResourceManager& manager) {
    cout << "\n=== REMOVE RESOURCE ===\n";
    string resourceId;
    if (!readResourceId(resourceId)) return;
    printResult(manager.removeResource(resourceId));
}

// Expected output: current resource handling each request + utilisation information.
static void reportScreen(const ResourceManager& manager) {
    const ResourceCircularQueue& queue = manager.getQueue();
    cout << "\n=== UTILISATION & ASSIGNMENT REPORT ===\n";
    if (queue.isEmpty()) {
        cout << "  No resources registered yet.\n";
        return;
    }

    cout << "\n  Current assignments (which resource is handling which parcel/request):\n";
    int active = 0;
    for (int i = 0; i < queue.size(); i++) {
        const Resource& r = *queue.at(i);
        if (r.status == ResourceStatus::Occupied) {
            cout << "    " << left << setw(10) << r.currentParcelId
                 << setw(10) << (r.currentRequestId.empty() ? "-" : r.currentRequestId)
                 << setw(22) << toText(r.currentService) << "-> " << r.resourceId
                 << " (" << r.location << ")\n";
            active++;
        }
    }
    if (active == 0) cout << "    (none)\n";

    cout << "\n  Transactions handled per resource:\n";
    int totalDone = 0;
    const Resource* busiest = queue.at(0);
    for (int i = 0; i < queue.size(); i++) {
        const Resource& r = *queue.at(i);
        cout << "    " << left << setw(6) << r.resourceId << setw(26) << toText(r.type)
             << r.transactionsHandled << "\n";
        totalDone += r.transactionsHandled;
        if (r.transactionsHandled > busiest->transactionsHandled) busiest = &r;
    }

    int occupied = manager.countByStatus(ResourceStatus::Occupied);
    cout << "\n  Total transactions completed : " << totalDone << "\n";
    cout << "  Busiest resource             : " << busiest->resourceId
         << " (" << busiest->transactionsHandled << ")\n";
    cout << "  Current utilisation          : " << occupied << " of " << queue.size()
         << " resources occupied (" << (occupied * 100 / queue.size()) << "%)\n";
}

// ======================================================================
// Main menu
// ======================================================================

int runTask3Module(ResourceManager& manager) {
    while (true) {
        cout << "\n=== TASK 3: COLLECTION COUNTER & DELIVERY RESOURCE MANAGEMENT ===\n"
             << " 1. Register a new resource\n"
             << " 2. Display all resources & availability\n"
             << " 3. Auto-assign parcel/request (round-robin)\n"
             << " 4. Assign parcel/request to a chosen resource\n"
             << " 5. Release resource (job finished)\n"
             << " 6. Update resource status\n"
             << " 7. Search resource / parcel\n"
             << " 8. Edit resource location\n"
             << " 9. Remove resource\n"
             << "10. Utilisation & assignment report\n"
             << "11. Load sample resources (empty system only)\n"
             << " 0. Exit\n";
        int choice = 0;
        if (!readNumber("Choice: ", 0, 11, choice)) {
            cout << "\n(end of input) Exiting.\n";
            return 0;
        }
        switch (choice) {
            case 1:  registerScreen(manager); break;
            case 2:  showAllResources(manager); break;
            case 3:  autoAssignScreen(manager); break;
            case 4:  chosenAssignScreen(manager); break;
            case 5:  releaseScreen(manager); break;
            case 6:  statusScreen(manager); break;
            case 7:  searchScreen(manager); break;
            case 8:  locationScreen(manager); break;
            case 9:  removeScreen(manager); break;
            case 10: reportScreen(manager); break;
            case 11: printResult(manager.loadSampleResources()); break;
            case 0:  cout << "Goodbye.\n"; return 0;
        }
    }
}

}  // namespace task3
