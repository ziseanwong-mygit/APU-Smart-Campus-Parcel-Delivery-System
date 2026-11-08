// main.cpp
// Purpose: thin launcher. "--data <path>" makes the program use another parcel file instead of
// data/task1_parcels.csv (the scripted tests use it so they never touch the real data).
// The team's integration main will replace this file.

// Task 1: main.cpp
// Keep it for running task 1
#include <string>

#include "task1/Task1Api.hpp"

int main(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--data" && i + 1 < argc) {
            task1::setDataFilePath(argv[++i]);
        }
    }
    return task1::runTask1Module();
// =============================================================================
// SMART CAMPUS PARCEL COLLECTION AND DELIVERY MANAGEMENT SYSTEM
// INTEGRATED C++ PROTOTYPE (TASKS 1 - 5 MASTER LAUNCHER & BRIDGE)
// COURSE: CT077-3-2-DSTR Data Structures (Assignment 2)
// =============================================================================
//
// TEAM MEMBERS & COMPULSORY DATA STRUCTURES INTEGRATED:
// - Task 1 (Wong Zi Sean)  : Parcel Intake, Sorting & Processing Module
//                            (Uses Task 1 Validators, StatusRules, DateTimeUtil)
// - Task 2 (Lim Shu Ye)    : Parcel Service & Collection Management Module
//                            [Priority Queue (Doubly Linked) + FIFO Linked Queue]
// - Task 3 (Ong Zinn Hong) : Collection Counter & Delivery Resource Management
//                            [Circular Queue (Array-Based Round-Robin)]
// - Task 4 (Ooi Ker Min)   : Parcel Activity & Record Management Module
//                            [Stack (LIFO Linked Undo Stack) + Linked Lists]
// - Task 5 (Ong Jyong Vey) : Parcel Category Organisation Module
//                            [Binary Search Tree / Self-Balancing AVL Tree]
//
// HOW TO COMPILE & RUN (ONE COMMAND, ZERO TEAMMATE CODE MODIFICATIONS):
//   g++ -std=c++17 main.cpp -o ParcelSystem
//   ./ParcelSystem        (or ParcelSystem.exe on Windows)
// =============================================================================

#define INTEGRATED_SYSTEM_BUILD

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <ctime>
#include <iomanip>
#include <cstdlib>
#include <limits>
#include <cctype>
#include <climits>
#include <cstdio>

// -----------------------------------------------------------------------------
// 1. INCLUDE TASK 1 (Wong Zi Sean - Unmodified files in "Task 1/" or "task1/")
// -----------------------------------------------------------------------------
#if __has_include("Task 1/Parcel.cpp")
    #include "Task 1/Parcel.cpp"
    #include "Task 1/StatusRules.cpp"
    #include "Task 1/StringUtil.cpp"
    #include "Task 1/DateTimeUtil.cpp"
    #define isDigitChar task1_validator_isDigitChar
    #include "Task 1/Validator.cpp"
    #undef isDigitChar
    #include "Task 1/InputHelper.cpp"
    #include "Task 1/Task1Menu.cpp"
    #include "Task 1/Task1Api.cpp"
    #include "Task 1/SelfTest.cpp"
#elif __has_include("task1/Parcel.cpp")
    #include "task1/Parcel.cpp"
    #include "task1/StatusRules.cpp"
    #include "task1/StringUtil.cpp"
    #include "task1/DateTimeUtil.cpp"
    #define isDigitChar task1_validator_isDigitChar
    #include "task1/Validator.cpp"
    #undef isDigitChar
    #include "task1/InputHelper.cpp"
    #include "task1/Task1Menu.cpp"
    #include "task1/Task1Api.cpp"
    #include "task1/SelfTest.cpp"
#endif

// -----------------------------------------------------------------------------
// 2. INCLUDE TASK 2 (Lim Shu Ye - Modular files in "Task 2/" or "task2/")
// -----------------------------------------------------------------------------
#if __has_include("Task 2/ServiceRequest.cpp")
    #include "Task 2/ServiceRequest.cpp"
    #include "Task 2/ServicePriorityQueue.cpp"
    #include "Task 2/ServiceExecutionQueue.cpp"
    #include "Task 2/ServiceRequestManager.cpp"
    #include "Task 2/Task2Menu.cpp"
#elif __has_include("task2/ServiceRequest.cpp")
    #include "task2/ServiceRequest.cpp"
    #include "task2/ServicePriorityQueue.cpp"
    #include "task2/ServiceExecutionQueue.cpp"
    #include "task2/ServiceRequestManager.cpp"
    #include "task2/Task2Menu.cpp"
#endif

// -----------------------------------------------------------------------------
// 3. INCLUDE TASK 3 (Ong Zinn Hong - Unmodified files in "Task 3/" or "task3/")
// -----------------------------------------------------------------------------
#if __has_include("Task 3/Resource.cpp")
    #include "Task 3/Resource.cpp"
    #include "Task 3/ResourceCircularQueue.cpp"
    #include "Task 3/ResourceManager.cpp"
    #include "Task 3/Task3Menu.cpp"
#elif __has_include("task3/Resource.cpp")
    #include "task3/Resource.cpp"
    #include "task3/ResourceCircularQueue.cpp"
    #include "task3/ResourceManager.cpp"
    #include "task3/Task3Menu.cpp"
#endif

// -----------------------------------------------------------------------------
// 4. INCLUDE TASK 4 (Ooi Ker Min - Unmodified "Task 4/Task4_ParcelActivity.cpp")
//    Wrapped inside namespace task4_module with #define main so Task 4's
//    standalone main() becomes task4_module::runTask4Standalone() without
//    editing a single character of Task4_ParcelActivity.cpp.
// -----------------------------------------------------------------------------
namespace task4_module {
#define main runTask4Standalone
#if __has_include("Task 4/Task4_ParcelActivity.cpp")
    #include "Task 4/Task4_ParcelActivity.cpp"
#elif __has_include("task4/Task4_ParcelActivity.cpp")
    #include "task4/Task4_ParcelActivity.cpp"
#endif
#undef main
} // namespace task4_module

// -----------------------------------------------------------------------------
// 5. INCLUDE TASK 5 (Ong Jyong Vey - Unmodified files in "Task 5/" or "task5/")
// -----------------------------------------------------------------------------
#if __has_include("Task 5/ParcelBST.cpp")
    #include "Task 5/ParcelBST.cpp"
    #define readLine task5_readLine
    #define printMenu task5_printMenu
    #include "Task 5/Task5Menu.cpp"
    #undef readLine
    #undef printMenu
#elif __has_include("task5/ParcelBST.cpp")
    #include "task5/ParcelBST.cpp"
    #define readLine task5_readLine
    #define printMenu task5_printMenu
    #include "task5/Task5Menu.cpp"
    #undef readLine
    #undef printMenu
#endif

// =============================================================================
// SECTION 6: SHARED SYSTEM STATE & CROSS-MODULE ADAPTER BRIDGE
// =============================================================================

namespace integration {

using std::string;
using std::cout;
using std::cin;
using std::endl;

static task2::ServiceRequestManager g_task2Manager;
static task3::ResourceManager       g_task3Manager;
static ParcelBST                    g_task5Tree(true); // AVL balanced mode by default
static bool                         g_task4Loaded = false;

string toCanonicalParcelID(const string& rawID) {
    string s = task2::toUpperStr(task2::trimStr(rawID));
    if (isValidParcelID(s)) return s;
    string digits;
    for (size_t i = 0; i < s.size(); ++i) {
        if (task2::isDigitCharT2(s[i])) digits += s[i];
    }
    if (digits.empty()) digits = "000001";
    while (digits.size() < 6) digits = "0" + digits;
    if (digits.size() > 6) digits = digits.substr(digits.size() - 6);
    return "P" + digits + "AA";
}

string toCanonicalRecipientID(const string& rawRecID) {
    string s = task2::toUpperStr(task2::trimStr(rawRecID));
    if (isValidRecipientID(s)) return s;
    string digits;
    for (size_t i = 0; i < s.size(); ++i) {
        if (task2::isDigitCharT2(s[i])) digits += s[i];
    }
    if (digits.empty()) digits = "000001";
    while (digits.size() < 6) digits = "0" + digits;
    if (digits.size() > 6) digits = digits.substr(digits.size() - 6);
    return "R" + digits;
}

string toCanonicalIsoDateTime(const string& rawDT) {
    string s = task2::trimStr(rawDT);
    if (isValidDateTime(s)) return s;
    if (s.size() == 16 && s[4] == '-' && s[7] == '-' && (s[10] == ' ' || s[10] == 'T')) {
        string iso = s.substr(0, 10) + "T" + s.substr(11, 5) + ":00Z";
        if (isValidDateTime(iso)) return iso;
    }
    if (s.size() == 19 && s[4] == '-' && s[7] == '-' && (s[10] == ' ' || s[10] == 'T')) {
        string iso = s.substr(0, 10) + "T" + s.substr(11, 8) + "Z";
        if (isValidDateTime(iso)) return iso;
    }
    return "2026-11-06T09:00:00Z";
}

string toCanonicalName(const string& rawName) {
    string out;
    for (size_t i = 0; i < rawName.size(); ++i) {
        char c = rawName[i];
        if (isLetterChar(c) || c == ' ' || c == '-' || c == '.' || c == '\'') {
            out += c;
        }
    }
    out = task2::trimStr(out);
    return out.empty() ? "Campus Recipient" : out;
}

string toCanonicalCompany(const string& rawComp) {
    string out;
    for (size_t i = 0; i < rawComp.size(); ++i) {
        char c = rawComp[i];
        if (isLetterChar(c) || isDigitChar(c) || c == ' ' || c == '-' || c == '&') {
            out += c;
        }
    }
    out = task2::trimStr(out);
    return out.empty() ? "Campus Express" : out;
}

task3::ServiceType toTask3ServiceEnum(const string& st) {
    if (st == "Recipient Collection") return task3::ServiceType::RecipientCollection;
    if (st == "Campus Delivery")      return task3::ServiceType::CampusDelivery;
    if (st == "Special Handling")     return task3::ServiceType::SpecialHandling;
    if (st == "Return to Sender")     return task3::ServiceType::ReturnToSender;
    if (st == "Re-delivery")          return task3::ServiceType::Redelivery;
    return task3::ServiceType::RecipientCollection;
}

task3::ResourceType toTask3ResourceTypeEnum(const string& rt) {
    if (rt == "Collection Counter")       return task3::ResourceType::CollectionCounter;
    if (rt == "Delivery Desk")            return task3::ResourceType::DeliveryDesk;
    if (rt == "Special-Handling Counter") return task3::ResourceType::SpecialHandlingCounter;
    if (rt == "Delivery Personnel")       return task3::ResourceType::DeliveryPersonnel;
    return task3::ResourceType::CollectionCounter;
}

void ensureTask4MemoryLoaded() {
    if (!g_task4Loaded) {
        task4_module::freeAllRecords();
        while (!task4_module::undoStack.isEmpty()) task4_module::undoStack.pop();
        task4_module::activityHead = task4_module::activityTail = NULL;
        task4_module::loadParcels();
        task4_module::loadRequests();
        task4_module::loadResources();
        task4_module::loadActivities();
        g_task4Loaded = true;
    }
}

void syncParcelsIntoTask5BST() {
    task2::ParcelNodeType* p = g_task2Manager.getParcelHead();
    while (p != NULL) {
        Parcel bstParcel;
        bstParcel.parcelID        = toCanonicalParcelID(p->parcelID);
        bstParcel.recipientID     = toCanonicalRecipientID(p->recipientID);
        bstParcel.recipientName   = toCanonicalName(p->recipientName);
        bstParcel.deliveryCompany = toCanonicalCompany(p->deliveryCompany);
        bstParcel.parcelType      = isValidParcelType(p->parcelType) ? p->parcelType : "Standard Parcel";
        bstParcel.arrivalDateTime = toCanonicalIsoDateTime(p->arrivalDateTime);
        bstParcel.status          = isValidStatus(p->parcelStatus) ? p->parcelStatus : "Received";

        bstParcel.serviceType = NO_SERVICE;
        task2::RequestNodeType* reqCur = g_task2Manager.getMasterHead();
        while (reqCur != NULL) {
            if (task2::sameParcelID(reqCur->info.parcelID, p->parcelID) &&
                isValidServiceType(reqCur->info.serviceType)) {
                bstParcel.serviceType = reqCur->info.serviceType;
                if (reqCur->info.requestStatus == "Pending" || reqCur->info.requestStatus == "Processing") {
                    break;
                }
            }
            reqCur = reqCur->link;
        }

        string msg;
        if (g_task5Tree.search(bstParcel.parcelID) == NULL) {
            g_task5Tree.insert(bstParcel, msg);
        } else {
            g_task5Tree.update(bstParcel.parcelID, bstParcel, msg);
        }
        p = p->link;
    }
}

void initTask3ResourcesFromCSV() {
    ensureTask4MemoryLoaded();
    if (!g_task3Manager.getQueue().isEmpty()) return;

    task4_module::Resource* r = task4_module::resourceHead;
    while (r != NULL && !g_task3Manager.getQueue().isFull()) {
        task3::ResourceType rt = toTask3ResourceTypeEnum(r->resourceType);
        g_task3Manager.registerResource(rt, r->location + " [" + r->resourceID + "]");
        r = r->next;
    }

    r = task4_module::resourceHead;
    int idx = 0;
    while (r != NULL && idx < g_task3Manager.getQueue().size()) {
        if (r->currentStatus == "Occupied" && !r->currentParcelID.empty()) {
            string canonPID = toCanonicalParcelID(r->currentParcelID);
            task2::ServiceRequestRecord* req = g_task2Manager.findRequestById(r->currentRequestID);
            string sType = req ? req->serviceType : "Recipient Collection";
            const task3::Resource* qRes = g_task3Manager.getQueue().at(idx);
            if (qRes != NULL) {
                g_task3Manager.assignToChosen(
                    qRes->resourceId, canonPID, r->currentRequestID, toTask3ServiceEnum(sType));
            }
            if (req != NULL) {
                req->assignedResourceID = r->resourceID;
            }
        } else if (r->currentStatus == "Unavailable") {
            const task3::Resource* qRes = g_task3Manager.getQueue().at(idx);
            if (qRes != NULL) {
                g_task3Manager.updateStatus(qRes->resourceId, task3::ResourceStatus::Unavailable);
            }
        }
        r = r->next;
        ++idx;
    }
    g_task2Manager.rebuildActiveStructures();
}

} // namespace integration

// =============================================================================
// SECTION 7: DIRECT CROSS-MODULE SYNC FUNCTIONS FOR TASK 2 (NO FUNCTION POINTERS)
// =============================================================================

namespace task2 {

string syncTask2AssignResource(const string& parcelID,
                               const string& requestID,
                               const string& serviceType,
                               string& outNote) {
    using namespace integration;
    ensureTask4MemoryLoaded();
    string canonPID = toCanonicalParcelID(parcelID);
    task3::ServiceType sEnum = toTask3ServiceEnum(serviceType);

    task3::OpResult t3Res = g_task3Manager.assignAutomatic(canonPID, requestID, sEnum);
    outNote = t3Res.message;

    string expectedTypeStr = task3::toText(task3::requiredResourceFor(sEnum));
    task4_module::Resource* chosenCSVRes = NULL;

    task3::Resource* holder = g_task3Manager.findByParcel(canonPID);
    if (holder != NULL) {
        size_t lb = holder->location.find("[RES");
        size_t rb = holder->location.find(']', lb != string::npos ? lb : 0);
        if (lb != string::npos && rb != string::npos && rb > lb + 1) {
            string csvID = holder->location.substr(lb + 1, rb - lb - 1);
            chosenCSVRes = task4_module::findResource(csvID);
        }
    }
    if (chosenCSVRes == NULL) {
        task4_module::Resource* cur = task4_module::resourceHead;
        while (cur != NULL) {
            if (cur->resourceType == expectedTypeStr && cur->currentStatus == "Available") {
                chosenCSVRes = cur;
                break;
            }
            cur = cur->next;
        }
    }

    if (chosenCSVRes != NULL) {
        chosenCSVRes->currentStatus    = "Occupied";
        chosenCSVRes->currentParcelID  = parcelID;
        chosenCSVRes->currentRequestID = requestID;
        task4_module::saveResources();
        return chosenCSVRes->resourceID;
    }
    if (holder != NULL) {
        return holder->resourceId;
    }
    return "";
}

bool syncTask2ReleaseResource(const string& parcelID,
                              const string& requestID,
                              string& outReleasedResID,
                              string& outNote) {
    using namespace integration;
    ensureTask4MemoryLoaded();
    string canonPID = toCanonicalParcelID(parcelID);

    task3::Resource* holder = g_task3Manager.findByParcel(canonPID);
    if (holder == NULL && !requestID.empty()) {
        holder = g_task3Manager.findByRequest(requestID);
    }
    if (holder != NULL) {
        task3::OpResult rel = g_task3Manager.releaseResource(holder->resourceId);
        outNote = rel.message;
    }

    task4_module::Resource* cur = task4_module::resourceHead;
    while (cur != NULL) {
        if ((cur->currentParcelID == parcelID && !parcelID.empty()) ||
            (cur->currentRequestID == requestID && !requestID.empty()) ||
            (cur->resourceID == outReleasedResID && !outReleasedResID.empty())) {
            outReleasedResID = cur->resourceID;
            cur->currentStatus = "Available";
            cur->currentParcelID = "";
            cur->currentRequestID = "";
            int done = atoi(cur->transactionsHandled.c_str());
            ostringstream oss;
            oss << (done + 1);
            cur->transactionsHandled = oss.str();
            task4_module::saveResources();
            return true;
        }
        cur = cur->next;
    }
    return holder != NULL;
}

void syncTask2UpdateParcel(const string& parcelID,
                           const string& newParcelStatus,
                           const string& serviceType) {
    using namespace integration;
    ensureTask4MemoryLoaded();
    task4_module::Parcel* p4 = task4_module::findParcel(parcelID);
    if (p4 != NULL) {
        p4->parcelStatus = newParcelStatus;
        task4_module::saveParcels();
    }

    string canonPID = toCanonicalParcelID(parcelID);
    const Parcel* existingBST = g_task5Tree.search(canonPID);
    if (existingBST != NULL) {
        Parcel updated = *existingBST;
        if (isValidStatus(newParcelStatus)) updated.status = newParcelStatus;
        if (isValidServiceType(serviceType)) updated.serviceType = serviceType;
        string msg;
        g_task5Tree.update(canonPID, updated, msg);
    }
}

void syncTask2RecordActivity(const string& parcelID,
                             const string& requestID,
                             const string& resourceID,
                             const string& activityType,
                             const string& staffID,
                             const string& prevParcelStatus,
                             const string& newParcelStatus,
                             const string& prevReqStatus,
                             const string& newReqStatus,
                             const string& prevResStatus,
                             const string& newResStatus,
                             const string& description,
                             bool reversible) {
    using namespace integration;
    ensureTask4MemoryLoaded();
    task4_module::Parcel* p4 = task4_module::findParcel(parcelID);
    if (p4 != NULL && !newParcelStatus.empty()) {
        p4->parcelStatus = newParcelStatus;
    }
    task4_module::ServiceRequest* r4 = task4_module::findRequest(requestID);
    if (r4 == NULL && !requestID.empty()) {
        ServiceRequestRecord* r2 = g_task2Manager.findRequestById(requestID);
        if (r2 != NULL) {
            r4 = new task4_module::ServiceRequest;
            r4->requestID        = r2->requestID;
            r4->parcelID         = r2->parcelID;
            r4->recipientID      = r2->recipientID;
            r4->recipientName    = r2->recipientName;
            r4->serviceType      = r2->serviceType;
            r4->requestDateTime  = r2->requestDateTime;
            r4->requestStatus    = newReqStatus.empty() ? r2->requestStatus : newReqStatus;
            r4->requestDetails   = r2->requestDetails;
            r4->createdByStaffID = r2->createdByStaffID;
            r4->next             = NULL;
            task4_module::appendRequest(r4);
        }
    } else if (r4 != NULL && !newReqStatus.empty()) {
        r4->requestStatus = newReqStatus;
    }

    task4_module::Activity* a = new task4_module::Activity;
    a->activityID             = task4_module::makeActivityID();
    a->parcelID               = parcelID;
    a->requestID              = requestID;
    a->resourceID             = resourceID;
    a->activityType           = activityType;
    a->dateTime               = task4_module::currentDateTime();
    a->staffUserID            = staffID;
    a->previousParcelStatus   = prevParcelStatus;
    a->newParcelStatus        = newParcelStatus;
    a->previousRequestStatus  = prevReqStatus;
    a->newRequestStatus       = newReqStatus;
    a->previousResourceStatus = prevResStatus;
    a->newResourceStatus      = newResStatus;
    a->reversalOfActivityID   = "";
    a->description            = description;
    a->reversible             = reversible;
    a->reversed               = false;
    a->next                   = NULL;

    task4_module::appendActivity(a);
    task4_module::undoStack.push(a);
    task4_module::saveActivities();
}

} // namespace task2

// =============================================================================
// SECTION 8: INTEGRATED TASK 1 BRIDGE & SYSTEM-WIDE DASHBOARD
// =============================================================================

namespace integration {

void runIntegratedTask1Bridge() {
    while (true) {
        cout << "\n======================================================================\n";
        cout << "  TASK 1: PARCEL INTAKE, SORTING & PROCESSING MODULE\n";
        cout << "  (Integrated with Task 1 Validators/StatusRules, CSV & Task 5 BST)\n";
        cout << "======================================================================\n";
        cout << "  1. Register a New Arriving Parcel\n";
        cout << "  2. Display All Registered Parcels & Current Statuses\n";
        cout << "  3. Search & View Parcel Record by Parcel ID\n";
        cout << "  4. Sort & Route Incoming Parcel (Update Status via StatusRules)\n";
        cout << "  5. Run Task 1 Unit Self-Tests (task1::runSelfTests)\n";
        cout << "  6. Launch Original Task 1 Menu Shell (task1::runTask1Module)\n";
        cout << "  0. Return to Integrated Main Menu\n";
        cout << "----------------------------------------------------------------------\n";

        int choice = 0;
        if (!task2::promptNumber("Enter choice (0-6): ", 0, 6, choice)) return;
        if (choice == 0) return;

        switch (choice) {
            case 1: {
                cout << "\n--- 1. REGISTER A NEW ARRIVING PARCEL ---\n";
                string parcelID, recID, recName, company, notes;
                if (!task2::promptLine("  Parcel ID (e.g. P1021 or P001021AA): ", parcelID)) break;
                parcelID = task2::toUpperStr(parcelID);
                if (!task2::isValidParcelIDFormat(parcelID)) {
                    cout << "  [ERROR] Invalid Parcel ID format. Use P1021 or P001021AA.\n";
                    break;
                }
                if (g_task2Manager.findParcelById(parcelID) != NULL) {
                    cout << "  [ERROR] Duplicate Parcel ID: " << parcelID << " is already registered.\n";
                    break;
                }
                if (!task2::promptLine("  Recipient ID (e.g. REC021 or R000021): ", recID)) break;
                recID = task2::toUpperStr(recID);
                if (recID.empty()) {
                    cout << "  [ERROR] Recipient ID is required.\n";
                    break;
                }
                if (!task2::promptLine("  Recipient Name: ", recName)) break;
                task1::OpResult nameCheck = task1::validateRecipientName(recName);
                if (!nameCheck.ok) {
                    cout << "  [ERROR] " << nameCheck.message << "\n";
                    break;
                }
                if (!task2::promptLine("  Delivery Company (e.g. DHL, Pos Laju, J&T Express): ", company)) break;
                task1::OpResult compCheck = task1::validateCompany(company);
                if (!compCheck.ok) {
                    cout << "  [ERROR] " << compCheck.message << "\n";
                    break;
                }
                cout << "  Select Parcel Type / Category:\n";
                for (int i = 0; i < PARCEL_TYPE_COUNT; ++i) {
                    cout << "    " << (i + 1) << ". " << PARCEL_TYPES[i] << "\n";
                }
                int ptChoice = 1;
                if (!task2::promptNumber("  Parcel Type (1-5): ", 1, 5, ptChoice)) break;
                string pType = PARCEL_TYPES[ptChoice - 1];
                string catID = "CAT00" + std::to_string(ptChoice);
                if (!task2::promptLine("  Handling Notes (optional): ", notes)) break;
                if (notes.empty()) notes = "Registered at campus delivery centre";

                string nowStr = task2::currentLocalTimestamp();

                ensureTask4MemoryLoaded();
                task4_module::Parcel* np = new task4_module::Parcel;
                np->parcelID        = parcelID;
                np->recipientID     = recID;
                np->recipientName   = task1::normalizeName(recName);
                np->companyID       = "COMP001";
                np->deliveryCompany = company;
                np->parcelType      = pType;
                np->categoryID      = catID;
                np->arrivalDateTime = nowStr;
                np->parcelStatus    = "Received";
                np->handlingNotes   = notes;
                np->next            = NULL;
                task4_module::appendParcel(np);
                task4_module::saveParcels();

                g_task2Manager.loadFromCSV();
                syncParcelsIntoTask5BST();
                task2::syncTask2RecordActivity(
                    parcelID, "", "", "Parcel Registration", "STF001",
                    "", "Received", "", "", "", "",
                    "New parcel registered at delivery centre", false);

                cout << "  [OK] Parcel " << parcelID << " registered (Status: Received) and synced to CSV, Task 4 & Task 5 BST.\n";
                break;
            }
            case 2: {
                ensureTask4MemoryLoaded();
                task4_module::displayParcelList();
                break;
            }
            case 3: {
                string pid;
                if (!task2::promptLine("  Enter Parcel ID (e.g. P1001 or P001001AA): ", pid)) break;
                task2::ParcelNodeType* p = g_task2Manager.findParcelById(pid);
                if (p == NULL) {
                    cout << "  [NOT FOUND] Parcel '" << pid << "' does not exist.\n";
                } else {
                    cout << "\n  Parcel ID        : " << p->parcelID << " (Canonical BST Key: " << toCanonicalParcelID(p->parcelID) << ")\n"
                         << "  Recipient        : " << p->recipientID << " - " << p->recipientName << "\n"
                         << "  Delivery Company : " << p->deliveryCompany << " (" << p->companyID << ")\n"
                         << "  Parcel Type      : " << p->parcelType << " (" << p->categoryID << ")\n"
                         << "  Arrival Time     : " << p->arrivalDateTime << "\n"
                         << "  Current Status   : " << p->parcelStatus << "\n"
                         << "  Handling Notes   : " << p->handlingNotes << "\n";
                }
                break;
            }
            case 4: {
                string pid;
                if (!task2::promptLine("  Enter Parcel ID to sort/update (e.g. P1020): ", pid)) break;
                task2::ParcelNodeType* p = g_task2Manager.findParcelById(pid);
                if (p == NULL) {
                    cout << "  [ERROR] Parcel '" << pid << "' does not exist.\n";
                    break;
                }
                cout << "  Current Status of " << p->parcelID << ": " << p->parcelStatus << "\n";
                cout << "  Select Target Status:\n";
                for (int i = 0; i < STATUS_COUNT; ++i) {
                    cout << "    " << (i + 1) << ". " << PARCEL_STATUSES[i] << "\n";
                }
                int sChoice = 1;
                if (!task2::promptNumber("  Target Status (1-10): ", 1, STATUS_COUNT, sChoice)) break;
                string targetStatusStr = PARCEL_STATUSES[sChoice - 1];

                task1::ParcelStatus fromEnum = task1::ParcelStatus::Received;
                task1::ParcelStatus toEnum   = task1::ParcelStatus::Pending;
                for (int i = 0; i < task1::PARCEL_STATUS_COUNT; ++i) {
                    if (task1::toDisplay(static_cast<task1::ParcelStatus>(i)) == p->parcelStatus)
                        fromEnum = static_cast<task1::ParcelStatus>(i);
                    if (task1::toDisplay(static_cast<task1::ParcelStatus>(i)) == targetStatusStr)
                        toEnum = static_cast<task1::ParcelStatus>(i);
                }
                if (!task1::isTransitionAllowed(fromEnum, toEnum)) {
                    cout << "  [ERROR] Invalid transition from '" << p->parcelStatus << "' to '"
                         << targetStatusStr << "'. Allowed targets: "
                         << task1::allowedTargetsText(fromEnum) << "\n";
                    break;
                }
                string prevStatus = p->parcelStatus;
                p->parcelStatus = targetStatusStr;
                g_task2Manager.saveToCSV();
                task2::syncTask2UpdateParcel(p->parcelID, targetStatusStr, "None");
                task2::syncTask2RecordActivity(
                    p->parcelID, "", "", "Status Change", "STF001",
                    prevStatus, targetStatusStr, "", "", "", "",
                    "Parcel sorted/updated in Task 1", true);
                cout << "  [OK] Parcel " << p->parcelID << " updated from '" << prevStatus
                     << "' to '" << targetStatusStr << "'.\n";
                break;
            }
            case 5: {
                task1::runSelfTests();
                break;
            }
            case 6: {
                task1::runTask1Module();
                break;
            }
        }
    }
}

void displaySystemWideDashboard() {
    ensureTask4MemoryLoaded();
    int totalParcels = g_task2Manager.getParcelSize();
    int totalRequests = g_task2Manager.getMasterSize();

    int totalActivities = 0;
    for (task4_module::Activity* a = task4_module::activityHead; a != NULL; a = a->next) ++totalActivities;

    cout << "\n====================================================================================================\n";
    cout << "  SMART CAMPUS PARCEL SYSTEM - INTEGRATED DATA STRUCTURES & MODULE STATUS DASHBOARD\n";
    cout << "====================================================================================================\n";
    cout << "  [Task 1] Parcel Intake & Registry     : " << totalParcels
         << " parcels loaded from Parcels.csv (Transition table: 26 valid rules)\n";
    cout << "  [Task 2] Service Request Management   : " << totalRequests << " total requests | "
         << g_task2Manager.getPendingPriorityQueue().size() << " Pending in Linked Priority Queue | "
         << g_task2Manager.getProcessingFIFOQueue().size() << " in Linked FIFO Queue\n";
    if (g_task2Manager.getPendingPriorityQueue().peekNext() != NULL) {
        const task2::ServiceRequestRecord* top = g_task2Manager.getPendingPriorityQueue().peekNext();
        cout << "           -> Next Priority Request     : " << top->requestID << " (Parcel "
             << top->parcelID << ", " << top->serviceType << ", Score " << top->priorityScore << ")\n";
    }
    cout << "  [Task 3] Counter & Delivery Resources : " << g_task3Manager.getQueue().size() << "/"
         << task3::MAX_RESOURCES << " resources in Circular Queue (Front idx: "
         << g_task3Manager.getQueue().frontIndex() << ", Rear idx: "
         << g_task3Manager.getQueue().rearIndex() << ", Available: "
         << g_task3Manager.countByStatus(task3::ResourceStatus::Available) << ", Occupied: "
         << g_task3Manager.countByStatus(task3::ResourceStatus::Occupied) << ")\n";
    cout << "  [Task 4] Activity History & Undo Stack: " << totalActivities
         << " audit records in ParcelActivities.csv | Top Undo Stack: "
         << (task4_module::undoStack.peek() ? task4_module::undoStack.peek()->activityID : "Empty") << "\n";
    cout << "  [Task 5] Parcel Category BST / AVL    : " << g_task5Tree.size()
         << " parcels indexed in " << (g_task5Tree.isBalancedMode() ? "Self-Balancing AVL Tree" : "Plain BST")
         << " (Tree Height: " << g_task5Tree.height() << ")\n";
    cout << "====================================================================================================\n";
}

} // namespace integration

// =============================================================================
// SECTION 9: INTEGRATED SYSTEM MAIN ENTRY POINT
// =============================================================================

int main(int argc, char* argv[]) {
    using namespace integration;

    if (argc > 1 && std::string(argv[1]) == "--selftest") {
        int r1 = task1::runSelfTests();
        task2::ServiceRequestManager::runExceptionVerificationSuite();
        return r1;
    }

    if (!g_task2Manager.loadFromCSV("Parcels.csv", "ServiceRequests.csv")) {
        std::cout << "[Notice] Parcels.csv / ServiceRequests.csv not found in working directory; starting with empty state.\n";
    }
    ensureTask4MemoryLoaded();
    initTask3ResourcesFromCSV();
    syncParcelsIntoTask5BST();

    while (true) {
        std::cout << "\n================================================================================\n";
        std::cout << "      APU SMART CAMPUS PARCEL COLLECTION AND DELIVERY MANAGEMENT SYSTEM\n";
        std::cout << "                  INTEGRATED PROTOTYPE (TASKS 1 TO 5)\n";
        std::cout << "================================================================================\n";
        std::cout << "  1. Task 1 - Parcel Intake, Sorting & Processing Module      (Wong Zi Sean)\n";
        std::cout << "  2. Task 2 - Parcel Service & Collection Management Module   (Lim Shu Ye)\n";
        std::cout << "  3. Task 3 - Collection Counter & Delivery Resource Module   (Ong Zinn Hong)\n";
        std::cout << "  4. Task 4 - Parcel Activity & Record Management Module      (Ooi Ker Min)\n";
        std::cout << "  5. Task 5 - Parcel Category Organisation Module (BST/AVL)   (Ong Jyong Vey)\n";
        std::cout << "  6. System-Wide Dashboard (View Live State of All 5 Data Structures)\n";
        std::cout << "  0. Save All Data & Exit System\n";
        std::cout << "--------------------------------------------------------------------------------\n";

        int choice = 0;
        if (!task2::promptNumber("Select Module (0-6): ", 0, 6, choice)) {
            std::cout << "\n(End of input) Saving and exiting system.\n";
            break;
        }

        if (choice == 0) {
            g_task2Manager.saveToCSV();
            if (g_task4Loaded) task4_module::saveAllData();
            std::cout << "\nAll CSV records saved. Thank you for using the Smart Campus Parcel System!\n";
            break;
        }

        switch (choice) {
            case 1:
                runIntegratedTask1Bridge();
                break;
            case 2:
                task2::runTask2Menu(g_task2Manager);
                break;
            case 3:
                task3::runTask3Module(g_task3Manager);
                break;
            case 4:
                g_task2Manager.saveToCSV();
                task4_module::freeAllRecords();
                while (!task4_module::undoStack.isEmpty()) task4_module::undoStack.pop();
                task4_module::activityHead = task4_module::activityTail = NULL;
                g_task4Loaded = false;
                task4_module::runTask4Standalone();
                g_task2Manager.loadFromCSV("Parcels.csv", "ServiceRequests.csv");
                ensureTask4MemoryLoaded();
                syncParcelsIntoTask5BST();
                break;
            case 5:
                syncParcelsIntoTask5BST();
                runTask5Menu(g_task5Tree);
                break;
            case 6:
                displaySystemWideDashboard();
                break;
        }
    }

    if (g_task4Loaded) {
        task4_module::freeAllRecords();
    }
    return 0;
}
