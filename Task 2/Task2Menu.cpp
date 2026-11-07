// Task2Menu.cpp
// Purpose: Console user interface for Task 2 (reads user input, calls ServiceRequestManager,
// and prints formatted results).
// Author: Lim Shu Ye (TP077096)
#include "Task2Menu.hpp"

#include <iostream>
#include <cstdlib>

namespace task2 {

bool promptLine(const string& label, string& out) {
    cout << label;
    if (!getline(cin, out)) return false;
    out = trimStr(out);
    return true;
}

bool promptNumber(const string& label, int minVal, int maxVal, int& out) {
    string input;
    while (promptLine(label, input)) {
        if (!input.empty() && input.size() <= 3) {
            bool ok = true;
            for (size_t i = 0; i < input.size(); ++i) {
                if (!isDigitCharT2(input[i])) ok = false;
            }
            if (ok) {
                int v = atoi(input.c_str());
                if (v >= minVal && v <= maxVal) {
                    out = v;
                    return true;
                }
            }
        }
        cout << "  Invalid choice. Please enter a number from " << minVal << " to " << maxVal << ".\n";
    }
    return false;
}

void runTask2Menu(ServiceRequestManager& manager) {
    while (true) {
        cout << "\n======================================================================\n";
        cout << "  SMART CAMPUS PARCEL MANAGEMENT SYSTEM\n";
        cout << "  TASK 2: PARCEL SERVICE & COLLECTION MANAGEMENT (LIM SHU YE)\n";
        cout << "  Structures: Linked Priority Queue (Doubly) + Linked FIFO Queue\n";
        cout << "======================================================================\n";
        cout << "  1. Create a New Service Request\n";
        cout << "  2. Display Active Requests (Priority Queue Front->Rear & FIFO Queue)\n";
        cout << "  3. Determine Next Request to be Handled (Priority Rule & Tie-Break)\n";
        cout << "  4. Dispatch / Process Service Request (Pending -> Processing)\n";
        cout << "  5. Complete Collection / Delivery / Return (Processing -> Done)\n";
        cout << "  6. Cancel an Active Service Request\n";
        cout << "  7. Search & View Service Request Details (by Request ID / Parcel ID)\n";
        cout << "  8. View Completed, Cancelled & Returned Requests (Archive)\n";
        cout << "  9. Display Priority Queue Rear->Front (Doubly Linked prev Traversal)\n";
        cout << " 10. Run Automated Exception & Edge-Case Verification Suite\n";
        cout << "  0. Save & Exit Task 2 Menu\n";
        cout << "----------------------------------------------------------------------\n";

        int choice = 0;
        if (!promptNumber("Enter choice (0-10): ", 0, 10, choice)) {
            cout << "\n(End of input) Exiting Task 2.\n";
            return;
        }

        if (choice == 0) {
            manager.saveToCSV();
            cout << "  [OK] Task 2 data saved to CSV files. Returning...\n";
            return;
        }

        switch (choice) {
            case 1: {
                cout << "\n--- 1. CREATE A NEW SERVICE REQUEST ---\n";
                cout << "  (Tip: Parcel P1020 [Hannah Lee, REC020] is 'Received' and ready for a new request)\n";
                string parcelID, recID, recName, details, staffID;
                if (!promptLine("  Parcel ID (e.g. P1020): ", parcelID)) break;
                ParcelNodeType* p = manager.findParcelById(parcelID);
                if (p != NULL) {
                    cout << "  [Parcel Found] " << p->parcelID << " | Registered Recipient: "
                         << p->recipientID << " (" << p->recipientName << ") | Type: "
                         << p->parcelType << " | Status: " << p->parcelStatus << "\n";
                }
                if (!promptLine("  Recipient ID (press Enter to use parcel's " +
                                    (p ? p->recipientID : "RecipientID") + ", or type to verify): ", recID)) break;
                if (!promptLine("  Recipient Name (press Enter to use parcel's name, or type to verify): ", recName)) break;

                cout << "  Select Service Type:\n";
                for (int i = 0; i < SERVICE_TYPE_COUNT; ++i) {
                    cout << "    " << (i + 1) << ". " << VALID_SERVICE_TYPES[i] << "\n";
                }
                int stChoice = 1;
                if (!promptNumber("  Service Type (1-5): ", 1, SERVICE_TYPE_COUNT, stChoice)) break;
                string serviceType = VALID_SERVICE_TYPES[stChoice - 1];

                if (!promptLine("  Request Details / Instructions: ", details)) break;
                if (!promptLine("  Created By Staff ID (e.g. STF001, Enter = STF001): ", staffID)) break;

                Task2Result res = manager.createServiceRequest(
                    "", parcelID, recID, recName, serviceType, details, staffID);
                cout << (res.ok ? "\n  [OK] " : "\n  [ERROR] ") << res.message << "\n";
                break;
            }
            case 2: {
                manager.displayActiveRequests(false);
                break;
            }
            case 3: {
                manager.displayNextRequestDecision();
                break;
            }
            case 4: {
                cout << "\n--- 4. DISPATCH / PROCESS SERVICE REQUEST (Pending -> Processing) ---\n";
                manager.displayNextRequestDecision();
                string reqID, staffID;
                if (!promptLine("  Press Enter to process the Top Priority Request above, or enter a specific Request ID: ", reqID)) break;
                if (!promptLine("  Staff ID performing dispatch (Enter = STF001): ", staffID)) break;
                Task2Result res = manager.startProcessingRequest(reqID, staffID);
                cout << (res.ok ? "\n  [OK] " : "\n  [ERROR] ") << res.message << "\n";
                break;
            }
            case 5: {
                cout << "\n--- 5. COMPLETE COLLECTION / DELIVERY / RETURN (Processing -> Completed/Returned) ---\n";
                if (manager.getProcessingFIFOQueue().isEmpty()) {
                    cout << "  [Notice] No requests are currently in Processing state.\n";
                } else {
                    const ServiceRequestRecord* front = manager.getProcessingFIFOQueue().peekFront();
                    cout << "  Front of Processing FIFO Queue: " << front->requestID
                         << " | Parcel: " << front->parcelID << " | Recipient: "
                         << front->recipientID << " (" << front->recipientName << ") | Service: "
                         << front->serviceType << "\n";
                }
                string reqID, verifyRecID, note, staffID;
                if (!promptLine("  Request ID to complete (press Enter for FIFO front): ", reqID)) break;
                if (!promptLine("  Verify Recipient ID for handover security (or press Enter to auto-verify): ", verifyRecID)) break;
                if (!promptLine("  Completion / Handover Note: ", note)) break;
                if (!promptLine("  Staff ID confirming completion (Enter = STF001): ", staffID)) break;

                Task2Result res = manager.finalizeProcessingRequest(reqID, verifyRecID, note, staffID);
                cout << (res.ok ? "\n  [OK] " : "\n  [ERROR] ") << res.message << "\n";
                break;
            }
            case 6: {
                cout << "\n--- 6. CANCEL AN ACTIVE SERVICE REQUEST ---\n";
                string reqID, reason, staffID;
                if (!promptLine("  Enter Request ID to cancel (e.g. REQ2001): ", reqID)) break;
                if (!promptLine("  Cancellation Reason: ", reason)) break;
                if (!promptLine("  Staff ID (Enter = STF005): ", staffID)) break;
                Task2Result res = manager.cancelServiceRequest(reqID, reason, staffID);
                cout << (res.ok ? "\n  [OK] " : "\n  [ERROR] ") << res.message << "\n";
                break;
            }
            case 7: {
                cout << "\n--- 7. SEARCH & VIEW SERVICE REQUEST DETAILS ---\n";
                string query;
                if (!promptLine("  Enter Request ID (e.g. REQ2011) or Parcel ID (e.g. P1011): ", query)) break;
                ServiceRequestRecord* found = manager.findRequestById(query);
                if (found != NULL) {
                    manager.displaySingleRequestDetails(*found);
                } else {
                    int matches = 0;
                    RequestNodeType* cur = manager.getMasterHead();
                    while (cur != NULL) {
                        if (sameParcelID(cur->info.parcelID, query)) {
                            manager.displaySingleRequestDetails(cur->info);
                            ++matches;
                        }
                        cur = cur->link;
                    }
                    if (matches == 0) {
                        cout << "  [NOT FOUND] No service request found matching '" << query << "'.\n";
                    }
                }
                break;
            }
            case 8: {
                manager.displayArchivedRequests(true);
                break;
            }
            case 9: {
                manager.displayActiveRequests(true);
                break;
            }
            case 10: {
                ServiceRequestManager::runExceptionVerificationSuite();
                break;
            }
        }
    }
}

} // namespace task2
