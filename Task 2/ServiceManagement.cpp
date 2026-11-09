// TASK 2 MENU: Create, View Active Requests, Update Service Request, Save & Exit
#include <iostream>
#include <string>
#include <cstdlib>
#include "ServicePriorityQueue.hpp"
#include "ServiceExecutionQueue.hpp"

using namespace std;

namespace task2 {

bool promptLine(const string& label, string& out) {
    cout << label;
    if (!getline(cin,out)) return false;
    out=trimStr(out); return true;
}

bool promptNumber(const string& label, int minValue, int maxValue, int& out) {
    string input;
    while (promptLine(label,input)) {
        bool valid=!input.empty();
        for (size_t i=0; i<input.size(); ++i) if (!isDigitCharT2(input[i])) valid=false;
        if (valid) {
            int value=atoi(input.c_str());
            if (value>=minValue && value<=maxValue) { out=value; return true; }
        }
        cout << "*Invalid selection. Enter a number from " << minValue << " to " << maxValue << ".\n" << endl ;
    }
    return false;
}

static bool promptStaffID(string& staffID) {
    do {
        if (!promptLine("Staff ID (ST01-ST30): ", staffID)) return false;
        if (!isValidStaffID(staffID))
            cout << "Invalid Staff ID. Enter ST01 to ST30 (e.g. ST04).\n" << endl;
    } while (!isValidStaffID(staffID));
    return true;
}

static void showCreateRequest(ServiceRequestManager& manager) {
    string parcelID, recipientID, details, staffID;
    ParcelNodeType* parcel = NULL;

    while (true) {
        if (!promptLine("\nEnter registered Parcel ID (0 to return to Main Menu): ", parcelID)) {
            cout << "\nReturning to Main Menu...\n";
            return;
        }

        if (parcelID == "0") {
            cout << "\nReturning to Main Menu...\n";
            return;
        }

        parcel = manager.findParcelById(parcelID);
        if (parcel == NULL) {
            cout << "\n[ERROR] Parcel ID does not exist.\n";
            cout << "Please enter another Parcel ID or enter 0 to return.\n";
            continue;
        }

        // Check whether this parcel already has a service request
        ServiceRequestRecord* existingRequest =
            manager.findAnyRequestByParcel(parcel->parcelID);

        if (existingRequest != NULL) {
            cout << "\n[ERROR] This parcel already has a service request.\n";
            cout << "Existing Request ID : "
                << existingRequest->requestID << "\n";
            cout << "Request Status      : "
                << existingRequest->requestStatus << "\n";
            cout << "A second service request for the same parcel is not allowed.\n";
            cout << "Please enter another Parcel ID or enter 0 to return.\n";

            continue;
        }

        // Valid parcel with no previous request
        break;
    }

    cout << "-------------------------------"
         << "\nREGISTERED PARCEL INFORMATION\n"
         << "-------------------------------\n"
         << "Parcel ID       : " << parcel->parcelID << "\n"
         << "Recipient ID    : " << parcel->recipientID << "\n"
         << "Recipient Name  : " << parcel->recipientName << "\n"
         << "Parcel Type     : " << parcel->parcelType << "\n"
         << "Parcel Status   : " << parcel->parcelStatus << "\n";
// Validate Recipient ID immediately
while (true) {
    if (!promptLine("Enter Recipient ID to verify (Enter = use registered ID): ", recipientID))
        return;

    // If staff presses Enter, use the registered Recipient ID
    if (recipientID.empty()) {
        recipientID = parcel->recipientID;
        cout << "[SUCCESS] Using registered Recipient ID: "
             << recipientID << "\n";
        break;
    }

    // Compare entered Recipient ID with the registered Recipient ID
    if (sameRecipientID(recipientID, parcel->recipientID)) {
        cout << "[SUCCESS] Recipient ID verified successfully.\n";
        break;
    }

    // Incorrect Recipient ID
    cout << "\n[ERROR] Recipient ID does not match the registered parcel!\n";
    cout << "Please enter the correct Recipient ID.\n\n";
}

    cout << "\n-----------------------------"
         << "\n    SELECT SERVICE TYPE\n"
         << "-----------------------------\n";
    for (int i=0;i<SERVICE_TYPE_COUNT;++i)
        cout << "  " << (i+1) << ". " << VALID_SERVICE_TYPES[i] << "\n";
    int serviceChoice=1;
    if (!promptNumber("Service Type (1-5): ",1,5,serviceChoice)) return;

    cout << "\n------------------------"
         << "\n    SELECT URGENCY\n"
         << "------------------------\n"
         << "1. Emergency / Urgent\n"
         << "2. Scheduled / Retry\n"
         << "3. Normal / Standard\n";
    int urgencyChoice=3;
    if (!promptNumber("Urgency (1-3): ",1,3,urgencyChoice)) return;
    if (!promptLine("\nRequest Details (optional): ",details)) return;
    if (!promptStaffID(staffID)) return;

    Task2Result result=manager.createServiceRequest(parcelID,recipientID,"",
        VALID_SERVICE_TYPES[serviceChoice-1],VALID_URGENCY_TYPES[urgencyChoice-1],details,staffID);
    cout << (result.ok?"[SUCCESS] ":"[ERROR] ") << result.message << "\n";
}

static void searchRequests(ServiceRequestManager& manager) {
    cout << "\n-----------------------------"
         << "\n   SEARCH SERVICE REQUESTS\n"
         << "-----------------------------\n"
         << "1. Search by Request ID\n"
         << "2. Search by Parcel ID\n"
         << "3. Search by Recipient ID\n";
    int choice=1;
    if (!promptNumber("Search option (1-3): ",1,3,choice)) return;
    string query;
    if (!promptLine("Enter search ID: ",query)) return;
    manager.displaySearchResults(choice==1?"request":(choice==2?"parcel":"recipient"),query);
}

static void viewActiveSubmenu(ServiceRequestManager& manager) {
    while (true) {
        cout << "\n================ VIEW ACTIVE SERVICE REQUESTS ================\n"
             << "  1. View Priority Queue\n"
             << "  2. View Normal Active Queue\n"
             << "  3. Search Request / Parcel / Recipient ID\n"
             << "  4. View All Request History\n"
             << "  0. Back to Main Menu\n";
        int choice=0;
        if (!promptNumber("Choice (0-4): ",0,4,choice) || choice==0) return;
        if (choice==1) manager.displayPriorityQueue();
        else if (choice==2) manager.displayNormalActiveQueue();
        else if (choice==3) searchRequests(manager);
        else if (choice==4) manager.displayRequestHistory();
    }
}


static void updateServiceRequest(ServiceRequestManager& manager) {
    string requestID;
    ServiceRequestRecord* request = NULL;

    // Keep asking until a valid Request ID is entered or staff exits
    while (true) {

        if (!promptLine(
                "\nEnter Request ID to update (0 to return to Main Menu): ",
                requestID))
            return;

        // Allow staff to return to the main menu
        if (requestID == "0") {
            cout << "\nReturning to Main Menu...\n";
            return;
        }

        // Rebuild active structures before searching
        manager.rebuildActiveStructures();

        // Search for the Request ID
        request = manager.findRequestById(requestID);

        // If Request ID does not exist, ask again
        if (request == NULL) {
            cout << "\n[ERROR] Request ID not found.\n";
            cout << "Please enter a valid Request ID or enter 0 to return.\n";
            continue;
        }

        // Valid Request ID found
        break;
    }

    // Display the selected request details
    manager.displayRequestDetails(*request);

    // Handle Pending requests
    if (request->requestStatus == "Pending") {

        cout << "\nAVAILABLE ACTIONS\n"
             << "  1. Process Request\n"
             << "  2. Cancel Request\n"
             << "  0. Back\n";

        int action = 0;

        if (!promptNumber("Select action (0-2): ", 0, 2, action) || action == 0)
            return;

        if (action == 1) {

            string staff;

            if (!promptStaffID(staff))
                return;

            Task2Result result =
                manager.startProcessingRequest(requestID, staff);

            cout << (result.ok ? "[SUCCESS] " : "[ERROR] ")
                 << result.message << "\n";

        } else {

            string reason, staff;

            if (!promptLine("Cancellation reason (required): ", reason)
                || !promptStaffID(staff))
                return;

            Task2Result result =
                manager.cancelServiceRequest(requestID, reason, staff);

            cout << (result.ok ? "[SUCCESS] " : "[ERROR] ")
                 << result.message << "\n";
        }
    }

    // Handle Processing requests
    else if (request->requestStatus == "Processing") {

        cout << "\nAVAILABLE ACTIONS\n"
             << "  1. Complete Request\n"
             << "  2. Return Request\n"
             << "  3. Cancel Request\n"
             << "  0. Back\n";

        int action = 0;

        if (!promptNumber("Select action (0-3): ", 0, 3, action) || action == 0)
            return;

        string staff;

        if (action == 1) {

            string verifyID, note;

            if (request->serviceType == "Recipient Collection") {
                if (!promptLine("Verify Recipient ID (required): ", verifyID))
                    return;
            }

            if (!promptLine("Completion note (optional): ", note)
                || !promptStaffID(staff))
                return;

            Task2Result result =
                manager.completeServiceRequest(requestID, verifyID, note, staff);

            cout << (result.ok ? "[SUCCESS] " : "[ERROR] ")
                 << result.message << "\n";
        }

        else if (action == 2) {

            string reason;

            if (!promptLine("Return reason (required): ", reason)
                || !promptStaffID(staff))
                return;

            Task2Result result =
                manager.returnServiceRequest(requestID, reason, staff);

            cout << (result.ok ? "[SUCCESS] " : "[ERROR] ")
                 << result.message << "\n";
        }

        else if (action == 3) {

            string reason;

            if (!promptLine("Cancellation reason (required): ", reason)
                || !promptStaffID(staff))
                return;

            Task2Result result =
                manager.cancelServiceRequest(requestID, reason, staff);

            cout << (result.ok ? "[SUCCESS] " : "[ERROR] ")
                 << result.message << "\n";
        }
    }

    // Handle terminal requests
    else {

        cout << "\n[INFO] This request is "
             << request->requestStatus
             << ". Completed, Returned and Cancelled requests cannot be updated again.\n";
    }
}


void runTask2Menu(ServiceRequestManager& manager) {
    while (true) {
        manager.rebuildActiveStructures();
        cout << "\n=============================================================\n"
             << "       TASK 2: PARCEL SERVICE & COLLECTION MANAGEMENT\n"
             << "-------------------------------------------------------------\n"
             << "  Priority Queue       : " << manager.getPendingPriorityQueue().size() << " Pending\n"
             << "  Normal Active Queue  : " << manager.getNormalActiveQueue().size() << " Pending\n"
             << "-------------------------------------------------------------\n"
             << "  1. Create a New Service Request\n"
             << "  2. View Active Service Requests\n"
             << "  3. Update Service Request\n"
             << "  0. Save & Exit\n"
             << "-------------------------------------------------------------\n";
        int choice=0;
        if (!promptNumber("Choice (0-3): ",0,3,choice) || choice==0) {
            if (manager.saveToCSV()) cout << "[SAVED] Task 2 datasets saved successfully.\n";
            else cout << "[WARNING] Could not save one or more Task 2 CSV datasets.\n";
            return;
        }
        if (choice==1) showCreateRequest(manager);
        else if (choice==2) {
            manager.displayOverallActiveRequests();
            viewActiveSubmenu(manager);
        } else if (choice==3) updateServiceRequest(manager);
    }
}

} // namespace task2

#ifndef INTEGRATED_SYSTEM_BUILD
int main() {
    task2::ServiceRequestManager manager;
    if (!manager.loadFromCSV("Parcels.csv","ServiceRequests.csv")) {
        cout << "[ERROR] Could not load Parcels.csv / ServiceRequests.csv.\n";
        return 1;
    }
    task2::runTask2Menu(manager);
    return 0;
}
#endif
