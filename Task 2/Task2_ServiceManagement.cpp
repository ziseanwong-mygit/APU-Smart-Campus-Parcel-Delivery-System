// =============================================================================
// FILE: Task 2/Task2_ServiceManagement.cpp
// MODULE: Task 2 - Main Menu & Workflow Controller
// AUTHOR: Lim Shu Ye (TP077096)
// PURPOSE: Displays the Task 2 menu and calls:
//          1. ServicePriorityQueue.hpp  (Priority Queue for Pending requests)
//          2. ServiceExecutionQueue.hpp (Normal FIFO Queue for Processing requests)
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
    if (!getline(cin, out)) return false;
    out = trimStr(out);
    return true;
}

bool promptNumber(const string& label, int minV, int maxV, int& out) {
    string s;
    while (promptLine(label, s)) {
        if (!s.empty() && s.size() <= 2) {
            bool ok = true;
            for (size_t i = 0; i < s.size(); ++i) if (!isDigitCharT2(s[i])) ok = false;
            if (ok) {
                int v = atoi(s.c_str());
                if (v >= minV && v <= maxV) { out = v; return true; }
            }
        }
        cout << "  Please enter a number from " << minV << " to " << maxV << ".\n";
    }
    return false;
}

// Main Menu Flow calling ServicePriorityQueue.hpp & ServiceExecutionQueue.hpp
void runTask2Menu(ServiceRequestManager& manager) {
    while (true) {
        cout << "\n======================================================================\n"
             << "  TASK 2: PARCEL SERVICE & COLLECTION MANAGEMENT (LIM SHU YE)\n"
             << "----------------------------------------------------------------------\n"
             << "  [Priority Queue : " << manager.getPendingPriorityQueue().size() << " Pending | "
             << "Normal FIFO Queue : " << manager.getProcessingFIFOQueue().size() << " Processing]\n"
             << "----------------------------------------------------------------------\n"
             << "  1. Create a New Service Request          (-> Priority Queue)\n"
             << "  2. Display Active Requests               (Priority Queue + Normal Queue)\n"
             << "  3. Determine Next Request to be Handled  (Priority & Tie-Break Rule)\n"
             << "  4. Dispatch Request for Processing       (Priority Queue -> Normal Queue)\n"
             << "  5. Complete Collection / Delivery / Return (Normal Queue -> Archive)\n"
             << "  6. Cancel an Active Service Request\n"
             << "  7. Search Service Request by Request ID or Parcel ID\n"
             << "  8. View Completed, Cancelled & Returned Requests (Archive)\n"
             << "  9. Display Priority Queue Rear->Front    (Doubly Linked prev Traversal)\n"
             << " 10. Run Automated Exception Verification Suite\n"
             << "  0. Save & Exit Task 2\n"
             << "----------------------------------------------------------------------\n";

        int ch = 0;
        if (!promptNumber("Choice (0-10): ", 0, 10, ch) || ch == 0) {
            manager.saveToCSV();
            return;
        }

        if (ch == 1) {
            string pid, rid, rname, det, sid;
            if (!promptLine("  Parcel ID (e.g. P1020): ", pid)) break;
            if (!promptLine("  Recipient ID (Enter = auto/verify): ", rid)) break;
            if (!promptLine("  Recipient Name (Enter = auto/verify): ", rname)) break;
            for (int i = 0; i < SERVICE_TYPE_COUNT; ++i)
                cout << "    " << (i + 1) << ". " << VALID_SERVICE_TYPES[i] << "\n";
            int st = 1;
            if (!promptNumber("  Service Type (1-5): ", 1, 5, st)) break;
            if (!promptLine("  Details: ", det) || !promptLine("  Staff ID (Enter = STF001): ", sid)) break;
            Task2Result r = manager.createServiceRequest(pid, rid, rname, VALID_SERVICE_TYPES[st - 1], det, sid);
            cout << (r.ok ? "  [OK] " : "  [ERROR] ") << r.message << "\n";
        } else if (ch == 2) {
            manager.displayActiveRequests(false);
        } else if (ch == 3) {
            manager.displayNextRequestDecision();
        } else if (ch == 4) {
            manager.displayNextRequestDecision();
            string rid, sid;
            if (!promptLine("  Request ID (Enter = top priority): ", rid) ||
                !promptLine("  Staff ID (Enter = STF001): ", sid)) break;
            Task2Result r = manager.startProcessingRequest(rid, sid);
            cout << (r.ok ? "  [OK] " : "  [ERROR] ") << r.message << "\n";
        } else if (ch == 5) {
            string rid, vrec, note, sid;
            if (!promptLine("  Request ID (Enter = FIFO front): ", rid) ||
                !promptLine("  Verify Recipient ID (Enter = auto): ", vrec) ||
                !promptLine("  Completion Note: ", note) ||
                !promptLine("  Staff ID (Enter = STF001): ", sid)) break;
            Task2Result r = manager.finalizeProcessingRequest(rid, vrec, note, sid);
            cout << (r.ok ? "  [OK] " : "  [ERROR] ") << r.message << "\n";
        } else if (ch == 6) {
            string rid, reason, sid;
            if (!promptLine("  Request ID to cancel: ", rid) ||
                !promptLine("  Reason: ", reason) ||
                !promptLine("  Staff ID (Enter = STF005): ", sid)) break;
            Task2Result r = manager.cancelServiceRequest(rid, reason, sid);
            cout << (r.ok ? "  [OK] " : "  [ERROR] ") << r.message << "\n";
        } else if (ch == 7) {
            string q;
            if (!promptLine("  Enter Request ID or Parcel ID: ", q)) break;
            ServiceRequestRecord* f = manager.findRequestById(q);
            if (!f) f = manager.findActiveRequestByParcel(q);
            if (f) cout << "  Found: " << f->requestID << " | Parcel: " << f->parcelID
                        << " | Recipient: " << f->recipientID << " (" << f->recipientName << ")"
                        << " | Service: " << f->serviceType << " | Score: " << f->priorityScore
                        << " | Status: " << f->requestStatus << " | Details: " << f->requestDetails << "\n";
            else cout << "  [NOT FOUND] No matching request for '" << q << "'.\n";
        } else if (ch == 8) {
            manager.displayArchivedRequests();
        } else if (ch == 9) {
            manager.getPendingPriorityQueue().displayQueue(true);
        } else if (ch == 10) {
            ServiceRequestManager::runExceptionVerificationSuite();
        }
    }
}

} // namespace task2

// Standalone entry point if compiled directly from Task 2/Task2_ServiceManagement.cpp
#ifndef INTEGRATED_SYSTEM_BUILD
int main() {
    task2::ServiceRequestManager manager;
    if (!manager.loadFromCSV("Parcels.csv", "ServiceRequests.csv")) {
        cout << "[Error] Could not load Parcels.csv / ServiceRequests.csv.\n";
    }
    task2::runTask2Menu(manager);
    return 0;
}
#endif
