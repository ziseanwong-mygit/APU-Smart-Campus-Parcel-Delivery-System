// =============================================================================
// FILE: Task 2/Task2_ServiceManagement.cpp
// TASK 2 MENU: Create, View Active Requests, Update Service Request, Save & Exit
// =============================================================================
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
            cout << "  Invalid Staff ID. Enter ST01 to ST30 (e.g. ST04).\n";
    } while (!isValidStaffID(staffID));
    return true;
}

static void showCreateRequest(ServiceRequestManager& manager) {
    string parcelID, recipientID, details, staffID;
    if (!promptLine("\nEnter registered Parcel ID: ",parcelID)) return;
    ParcelNodeType* parcel=manager.findParcelById(parcelID);
    if (!parcel) { cout << "[ERROR] Parcel ID not found in Parcels.csv.\n"; return; }

    cout << "\nREGISTERED PARCEL INFORMATION\n"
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

    cout << "\nSELECT SERVICE TYPE\n";
    for (int i=0;i<SERVICE_TYPE_COUNT;++i)
        cout << "  " << (i+1) << ". " << VALID_SERVICE_TYPES[i] << "\n";
    int serviceChoice=1;
    if (!promptNumber("Service Type (1-5): ",1,5,serviceChoice)) return;

    cout << "\nSELECT URGENCY\n"
         << "  1. Emergency / Urgent\n"
         << "  2. Scheduled / Retry\n"
         << "  3. Normal / Standard\n";
    int urgencyChoice=3;
    if (!promptNumber("Urgency (1-3): ",1,3,urgencyChoice)) return;
    if (!promptLine("Request Details (optional): ",details)) return;
    if (!promptStaffID(staffID)) return;

    Task2Result result=manager.createServiceRequest(parcelID,recipientID,"",
        VALID_SERVICE_TYPES[serviceChoice-1],VALID_URGENCY_TYPES[urgencyChoice-1],details,staffID);
    cout << (result.ok?"[SUCCESS] ":"[ERROR] ") << result.message << "\n";
}

static void searchRequests(ServiceRequestManager& manager) {
    cout << "\nSEARCH SERVICE REQUESTS\n"
         << "  1. Search by Request ID\n"
         << "  2. Search by Parcel ID\n"
         << "  3. Search by Recipient ID\n";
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
    if (!promptLine("\nEnter Request ID to update: ",requestID)) return;
    manager.rebuildActiveStructures();
    ServiceRequestRecord* request=manager.findRequestById(requestID);
    if (!request) { cout << "[ERROR] Request ID not found.\n"; return; }
    manager.displayRequestDetails(*request);

    if (request->requestStatus=="Pending") {
        cout << "AVAILABLE ACTIONS\n  1. Process Request\n  2. Cancel Request\n  0. Back\n";
        int action=0;
        if (!promptNumber("Select action (0-2): ",0,2,action) || action==0) return;
        if (action==1) {
            string staff;
            if (!promptStaffID(staff)) return;
            Task2Result result=manager.startProcessingRequest(requestID,staff);
            cout << (result.ok?"[SUCCESS] ":"[ERROR] ") << result.message << "\n";
        } else {
            string reason,staff;
            if (!promptLine("Cancellation reason (required): ",reason) || !promptStaffID(staff)) return;
            Task2Result result=manager.cancelServiceRequest(requestID,reason,staff);
            cout << (result.ok?"[SUCCESS] ":"[ERROR] ") << result.message << "\n";
        }
    } else if (request->requestStatus=="Processing") {
        cout << "AVAILABLE ACTIONS\n"
             << "  1. Complete Request\n"
             << "  2. Return Request\n"
             << "  3. Cancel Request\n"
             << "  0. Back\n";
        int action=0;
        if (!promptNumber("Select action (0-3): ",0,3,action) || action==0) return;
        string staff;
        if (action==1) {
            string verifyID, note;
            if (request->serviceType=="Recipient Collection") {
                if (!promptLine("Verify Recipient ID (required): ",verifyID)) return;
            }
            if (!promptLine("Completion note (optional): ",note) || !promptStaffID(staff)) return;
            Task2Result result=manager.completeServiceRequest(requestID,verifyID,note,staff);
            cout << (result.ok?"[SUCCESS] ":"[ERROR] ") << result.message << "\n";
        } else if (action==2) {
            string reason;
            if (!promptLine("Return reason (required): ",reason) || !promptStaffID(staff)) return;
            Task2Result result=manager.returnServiceRequest(requestID,reason,staff);
            cout << (result.ok?"[SUCCESS] ":"[ERROR] ") << result.message << "\n";
        } else {
            string reason;
            if (!promptLine("Cancellation reason (required): ",reason) || !promptStaffID(staff)) return;
            Task2Result result=manager.cancelServiceRequest(requestID,reason,staff);
            cout << (result.ok?"[SUCCESS] ":"[ERROR] ") << result.message << "\n";
        }
    } else {
        cout << "[INFO] This request is " << request->requestStatus
             << ". Completed, Returned and Cancelled requests cannot be updated again.\n";
    }
}

void runTask2Menu(ServiceRequestManager& manager) {
    while (true) {
        manager.rebuildActiveStructures();
        cout << "\n======================================================================\n"
             << "       TASK 2: PARCEL SERVICE & COLLECTION MANAGEMENT\n"
             << "----------------------------------------------------------------------\n"
             << "  Priority Queue       : " << manager.getPendingPriorityQueue().size() << " Pending\n"
             << "  Normal Active Queue  : " << manager.getNormalActiveQueue().size() << " Pending\n"
             << "----------------------------------------------------------------------\n"
             << "  1. Create a New Service Request\n"
             << "  2. View Active Service Requests\n"
             << "  3. Update Service Request\n"
             << "  0. Save & Exit\n"
             << "----------------------------------------------------------------------\n";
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
