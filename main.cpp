// SMART CAMPUS PARCEL COLLECTION AND DELIVERY MANAGEMENT SYSTEM
// COURSE: CT077-3-2-DSTR Data Structures (Assignment Part 2)

// - Task 1 (Wong Zi Sean)  : Parcel Intake, Sorting & Processing Module
// - Task 2 (Lim Shu Ye)    : Parcel Service & Collection Management Module
// - Task 3 (Ong Zinn Hong) : Collection Counter & Delivery Resource Management
// - Task 4 (Ooi Ker Min)   : Parcel Activity & Record Management Module
// - Task 5 (Ong Jyong Vey) : Parcel Category Organisation Module

// Visual Studio: allow localtime / sscanf without the _s versions (must come before any #include).
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif

#define INTEGRATED_SYSTEM_BUILD

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <iomanip>

// 1. INCLUDE TASK 1 (Wong Zi Sean - files in "Task 1/")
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

// 2. INCLUDE TASK 2 (Lim Shu Ye - files in "Task 2/")
#include "Task 2/ServiceManagement.cpp"

// 3. INCLUDE TASK 3 (Ong Zinn Hong - files in "Task 3/")
#include "Task 3/Resource.cpp"
#include "Task 3/ResourceCircularQueue.cpp"
#include "Task 3/ResourceManager.cpp"
#include "Task 3/Task3Menu.cpp"

// 4. INCLUDE TASK 4 (Ooi Ker Min - files in "Task 4/")
namespace task4_module {
#define main runTask4Standalone
#include "Task 4/Task4_ParcelActivity.cpp"
#undef main
} // namespace task4_module

#include "Task 5/ParcelBST.cpp"
#define readLine task5_readLine
#define printMenu task5_printMenu
#include "Task 5/Task5Menu.cpp"
#undef readLine
#undef printMenu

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
static ParcelBST                    g_task5Tree;
static bool                         g_task4Loaded = false;

// One team-wide ID format (P1001 / REC001), so IDs are only trimmed and upper-cased here.
string toCanonicalParcelID(const string& rawID) {
    return task2::toUpperStr(task2::trimStr(rawID));
}

string toCanonicalRecipientID(const string& rawRecID) {
    return task2::toUpperStr(task2::trimStr(rawRecID));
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

// "2026-11-06T09:00:00Z" (Task 1's internal text) -> "2026-11-06 09:00" (the team text used by the other tasks).
string toTeamDateTime(const string& iso) {
    if (iso.size() < 16) return iso;
    return iso.substr(0, 10) + " " + iso.substr(11, 5);
}

// Task 5's tree is an index of Task 1's parcels, rebuilt from scratch (names and companies exactly as Task 1
// stores them). It is rebuilt after other modules change parcels; Task 5's own insert/update/delete change
// Task 1 first and then the tree, so the AVL operations stay visible.
void syncParcelsIntoTask5BST() {
    g_task5Tree.clear();
    task1::ParcelList all = task1::sharedParcelService().allParcels();
    for (int i = 0; i < all.count; ++i) {
        const task1::Parcel& src = *all.items[i];
        Parcel bstParcel;
        bstParcel.parcelID        = src.parcelId;
        bstParcel.recipientID     = src.recipientId;
        bstParcel.recipientName   = src.recipientName;
        bstParcel.deliveryCompany = src.deliveryCompany;
        bstParcel.parcelType      = task1::toDisplay(src.type);
        bstParcel.arrivalDateTime = toTeamDateTime(src.arrivalDateTime);
        bstParcel.status          = task1::toDisplay(src.status);

        bstParcel.serviceType = NO_SERVICE;
        task2::RequestNodeType* reqCur = g_task2Manager.getMasterHead();
        while (reqCur != NULL) {
            if (task2::sameParcelID(reqCur->info.parcelID, src.parcelId) &&
                isValidServiceType(reqCur->info.serviceType)) {
                bstParcel.serviceType = reqCur->info.serviceType;
                if (reqCur->info.requestStatus == "Pending" || reqCur->info.requestStatus == "Processing") {
                    break;
                }
            }
            reqCur = reqCur->link;
        }

        string msg;
        if (!g_task5Tree.insert(bstParcel, msg)) {
            cout << "  [Task 5] Parcel " << bstParcel.parcelID << " not indexed: " << msg << "\n";
        }
    }
}

void copyTask1ParcelInto(const task1::Parcel& src, task2::ParcelNodeType& dst) {
    dst.parcelID        = src.parcelId;
    dst.recipientID     = src.recipientId;
    dst.recipientName   = src.recipientName;
    dst.deliveryCompany = src.deliveryCompany;
    dst.parcelType      = task1::toDisplay(src.type);
    dst.arrivalDateTime = toTeamDateTime(src.arrivalDateTime);
    dst.parcelStatus    = task1::toDisplay(src.status);
    dst.route           = task1::toDisplay(src.route);
    dst.lastUpdated     = toTeamDateTime(src.lastUpdated);
    dst.remarks         = src.remarks;
}

// Task 1 owns the parcel records. Task 2 keeps a mirror list (it looks parcels up and shows them); this
// rebuilds that mirror from Task 1, in Parcel ID order.
void refreshTask2Parcels() {
    g_task2Manager.clearParcels();
    task1::ParcelList all = task1::sharedParcelService().allParcels();
    for (int i = 1; i < all.count; ++i) {                 // insertion sort by Parcel ID (n is small)
        task1::Parcel* key = all.items[i];
        int j = i - 1;
        while (j >= 0 && all.items[j]->parcelId > key->parcelId) {
            all.items[j + 1] = all.items[j];
            --j;
        }
        all.items[j + 1] = key;
    }
    for (int i = 0; i < all.count; ++i) {
        task2::ParcelNodeType node;
        copyTask1ParcelInto(*all.items[i], node);
        node.link = NULL;
        g_task2Manager.insertParcelAtEnd(node);
    }
    g_task2Manager.rebuildActiveStructures();
}

// Same idea for Task 4's in-memory parcel list (its activity and undo lists are left alone).
void refreshTask4Parcels() {
    ensureTask4MemoryLoaded();
    while (task4_module::parcelHead != NULL) {
        task4_module::Parcel* next = task4_module::parcelHead->next;
        delete task4_module::parcelHead;
        task4_module::parcelHead = next;
    }
    for (const task2::ParcelNodeType* p = g_task2Manager.getParcelHead(); p != NULL; p = p->link) {
        task4_module::Parcel* np = new task4_module::Parcel;
        np->parcelID        = p->parcelID;
        np->recipientID     = p->recipientID;
        np->recipientName   = p->recipientName;
        np->deliveryCompany = p->deliveryCompany;
        np->parcelType      = p->parcelType;
        np->arrivalDateTime = p->arrivalDateTime;
        np->parcelStatus    = p->parcelStatus;
        np->route           = p->route;
        np->lastUpdated     = p->lastUpdated;
        np->remarks         = p->remarks;
        np->next            = NULL;
        task4_module::appendParcel(np);
    }
}

// Call after Task 1 (or anything that rewrote Parcels.csv) changed the parcels: every other module's view
// is rebuilt from Task 1.
void afterParcelOwnerChanged() {
    refreshTask2Parcels();
    refreshTask4Parcels();
    syncParcelsIntoTask5BST();
}

// Task 2 knows which service a resource's request asked for; Task 3 uses it when it loads an Occupied row.
task3::ServiceType serviceForResourceRow(const string& requestId, task3::ResourceType type) {
    task2::ServiceRequestRecord* req = g_task2Manager.findRequestById(requestId);
    if (req != NULL) return toTask3ServiceEnum(req->serviceType);
    switch (type) {
        case task3::ResourceType::DeliveryDesk:           return task3::ServiceType::ReturnToSender;
        case task3::ResourceType::SpecialHandlingCounter: return task3::ServiceType::SpecialHandling;
        case task3::ResourceType::DeliveryPersonnel:      return task3::ServiceType::CampusDelivery;
        default:                                          return task3::ServiceType::RecipientCollection;
    }
}

// Task 4 keeps its own in-memory resource list (for its activity and undo screens). It is rebuilt from Task 3,
// which owns the resources; Task 4's list is never written back.
void refreshTask4Resources() {
    ensureTask4MemoryLoaded();
    while (task4_module::resourceHead != NULL) {
        task4_module::Resource* next = task4_module::resourceHead->next;
        delete task4_module::resourceHead;
        task4_module::resourceHead = next;
    }
    const task3::ResourceCircularQueue& queue = g_task3Manager.getQueue();
    for (int i = 0; i < queue.size(); ++i) {
        const task3::Resource* r = queue.at(i);
        task4_module::Resource* nr = new task4_module::Resource;
        nr->resourceID         = r->resourceId;
        nr->resourceType       = task3::toText(r->type);
        nr->location           = r->location;
        nr->currentStatus      = task3::toText(r->status);
        nr->currentParcelID    = r->currentParcelId;
        nr->currentRequestID   = r->currentRequestId;
        nr->transactionsHandled = std::to_string(r->transactionsHandled);
        nr->next               = NULL;
        task4_module::appendResource(nr);
    }
}

void saveTask3Resources() {
    task3::OpResult saved = g_task3Manager.saveToCSV("Resources.csv");
    if (!saved.ok) cout << "  [Task 3] " << saved.message << "\n";
    refreshTask4Resources();
}

// The Task 3 menu can release a resource, break one down or move a job without Task 2 knowing. So the
// transaction count of every resource is noted before the menu opens, and afterwards each Processing request
// is checked against what Task 3 now says:
//   Task 3 still holds the job on a resource  -> the request is pointed at that resource (it may have moved)
//   the job is gone and the old resource finished one more job -> it was RELEASED: the request is completed
//                                              through Task 2 (so its parcel and activity are updated too)
//   the job is gone for any other reason      -> the request stays Processing but is shown without a resource
struct Task3Snapshot {
    string ids[task3::MAX_RESOURCES];
    int    done[task3::MAX_RESOURCES];
    task3::ResourceStatus status[task3::MAX_RESOURCES];
    string parcel[task3::MAX_RESOURCES];
    string request[task3::MAX_RESOURCES];
    int    count;
};

void snapshotTask3(Task3Snapshot& snap) {
    snap.count = 0;
    const task3::ResourceCircularQueue& queue = g_task3Manager.getQueue();
    for (int i = 0; i < queue.size() && snap.count < task3::MAX_RESOURCES; ++i) {
        snap.ids[snap.count]  = queue.at(i)->resourceId;
        snap.done[snap.count] = queue.at(i)->transactionsHandled;
        snap.status[snap.count]  = queue.at(i)->status;
        snap.parcel[snap.count]  = queue.at(i)->currentParcelId;
        snap.request[snap.count] = queue.at(i)->currentRequestId;
        ++snap.count;
    }
}

int transactionsBefore(const Task3Snapshot& snap, const string& resourceId) {
    for (int i = 0; i < snap.count; ++i) {
        if (snap.ids[i] == resourceId) return snap.done[i];
    }
    return -1;
}

// Parcel status while a request is being handled (same rule as Task 2's startProcessingRequest).
string parcelStatusWhileProcessing(const string& serviceType) {
    if (serviceType == "Recipient Collection") return "Ready for Collection";
    if (serviceType == "Campus Delivery" || serviceType == "Re-delivery") return "Out for Delivery";
    return "Processing";
}

void reconcileTask2WithTask3(const Task3Snapshot& before) {
    for (task2::RequestNodeType* n = g_task2Manager.getMasterHead(); n != NULL; n = n->link) {
        task2::ServiceRequestRecord& r = n->info;

        // A Pending request that was assigned in the Task 3 menu: Task 2 moves it to Processing.
        // It may still be at the resource, or it may already have been released during the same visit.
        if (r.requestStatus == "Pending") {
            const task3::Resource* handler = g_task3Manager.findByRequest(r.requestID);
            if (handler == NULL) {
                const task3::ResourceCircularQueue& queue = g_task3Manager.getQueue();
                for (int i = 0; i < queue.size() && handler == NULL; ++i) {
                    const task3::Resource* res = queue.at(i);
                    int was = transactionsBefore(before, res->resourceId);
                    if (res->lastRequestId == r.requestID && was >= 0 && res->transactionsHandled > was) handler = res;
                }
            }
            if (handler == NULL) continue;
            task2::Task2Result moved = g_task2Manager.applyRequestStatusChange(r.requestID, "Processing");
            if (!moved.ok) {
                cout << "  [Task 2] WARNING: " << r.requestID << " was assigned to " << handler->resourceId
                     << " in Task 3 but could not start: " << moved.message << "\n";
                continue;
            }
            r.assignedResourceID = handler->resourceId;
            task2::syncTask2UpdateParcel(r.parcelID, parcelStatusWhileProcessing(r.serviceType), r.serviceType);
            cout << "  [Task 2] " << r.requestID << ": Pending -> Processing (resource " << handler->resourceId << ").\n";
            // Falls through: if the resource already released it, it is completed below.
        }

        if (r.requestStatus != "Processing") continue;
        task3::Resource* holder = g_task3Manager.findByRequest(r.requestID);
        if (holder == NULL) holder = g_task3Manager.findByParcel(toCanonicalParcelID(r.parcelID));
        if (holder != NULL) {
            if (r.assignedResourceID != holder->resourceId) {
                cout << "  [Task 2] " << r.requestID << " is now handled by " << holder->resourceId << " (was "
                     << (r.assignedResourceID.empty() ? "none" : r.assignedResourceID) << ").\n";
                r.assignedResourceID = holder->resourceId;
            }
            continue;
        }
        const task3::Resource* old = r.assignedResourceID.empty() ? NULL : g_task3Manager.findById(r.assignedResourceID);
        int was = transactionsBefore(before, r.assignedResourceID);
        if (old != NULL && was >= 0 && old->transactionsHandled > was) {
            task2::Task2Result done = g_task2Manager.completeServiceRequest(
                r.requestID, r.recipientID, "Resource released in Task 3", r.createdByStaffID);
            cout << "  [Task 2] " << r.requestID << ": " << done.message << "\n";
        } else if (!r.assignedResourceID.empty()) {
            cout << "  [Task 2] WARNING: " << r.requestID << " (Processing) lost its resource "
                 << r.assignedResourceID << " in Task 3 and has none now.\n";
            r.assignedResourceID = "";
        }
    }
    g_task2Manager.saveToCSV();
}

// Task 3 owns the resources and Resources.csv: it loads them itself.
void initTask3ResourcesFromCSV() {
    if (!g_task3Manager.getQueue().isEmpty()) return;
    task3::OpResult loaded = g_task3Manager.loadFromCSV("Resources.csv", &serviceForResourceRow);
    cout << "[Task 3] " << loaded.message << "\n";
    // Task 2 shows the resource of each Processing request.
    const task3::ResourceCircularQueue& queue = g_task3Manager.getQueue();
    for (int i = 0; i < queue.size(); ++i) {
        const task3::Resource* r = queue.at(i);
        if (r->status == task3::ResourceStatus::Occupied && !r->currentRequestId.empty()) {
            task2::ServiceRequestRecord* req = g_task2Manager.findRequestById(r->currentRequestId);
            if (req != NULL) req->assignedResourceID = r->resourceId;
        }
    }
    g_task2Manager.rebuildActiveStructures();
    refreshTask4Resources();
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
    string canonPID = toCanonicalParcelID(parcelID);

    // Task 3 owns the resources: it picks one by its round-robin rule and keeps Resources.csv.
    task3::OpResult t3Res = g_task3Manager.assignAutomatic(canonPID, requestID, toTask3ServiceEnum(serviceType));
    outNote = t3Res.message;
    task3::Resource* holder = g_task3Manager.findByParcel(canonPID);
    if (holder == NULL) return "";
    saveTask3Resources();
    return holder->resourceId;
}

bool syncTask2ReleaseResource(const string& parcelID,
                              const string& requestID,
                              string& outReleasedResID,
                              string& outNote) {
    using namespace integration;
    string canonPID = toCanonicalParcelID(parcelID);

    task3::Resource* holder = g_task3Manager.findByParcel(canonPID);
    if (holder == NULL && !requestID.empty()) {
        holder = g_task3Manager.findByRequest(requestID);
    }
    if (holder == NULL) return false;
    outReleasedResID = holder->resourceId;
    task3::OpResult rel = g_task3Manager.releaseResource(holder->resourceId);
    outNote = rel.message;
    saveTask3Resources();
    return rel.ok;
}

void syncTask2UpdateParcel(const string& parcelID,
                           const string& newParcelStatus,
                           const string& serviceType) {
    using namespace integration;
    string canonPID = toCanonicalParcelID(parcelID);

    // Task 1 owns the parcel record: the change goes through its status rules, then Parcels.csv is saved.
    task1::ParcelService& owner = task1::sharedParcelService();
    task1::ParcelStatus target = task1::ParcelStatus::Pending;
    bool known = false;
    for (int i = 0; i < task1::PARCEL_STATUS_COUNT; ++i) {
        if (task1::toDisplay(static_cast<task1::ParcelStatus>(i)) == newParcelStatus) {
            target = static_cast<task1::ParcelStatus>(i);
            known = true;
        }
    }
    const task1::Parcel* current = owner.findById(canonPID);
    if (!known) {
        cout << "  [Task 1] Unknown parcel status '" << newParcelStatus << "': parcel left unchanged.\n";
    } else if (current != NULL && current->status != target) {
        task1::OpResult changed = owner.changeStatus(canonPID, target, "");
        if (changed.ok) {
            task1::saveSharedParcels();
        } else {
            cout << "  [Task 1] Status change refused: " << changed.message << "\n";
        }
    }

    // Task 1's record is the truth: copy it back into Task 2's and Task 4's views of the parcel.
    const task1::Parcel* truth = owner.findById(canonPID);
    string actualStatus = truth != NULL ? task1::toDisplay(truth->status) : newParcelStatus;
    if (truth != NULL) {
        task2::ParcelNodeType* mirror2 = g_task2Manager.findParcelById(canonPID);
        if (mirror2 != NULL) {
            task2::ParcelNodeType* keepLink = mirror2->link;
            copyTask1ParcelInto(*truth, *mirror2);
            mirror2->link = keepLink;
        }
    }
    ensureTask4MemoryLoaded();
    task4_module::Parcel* p4 = task4_module::findParcel(parcelID);
    if (p4 != NULL && truth != NULL) {
        p4->parcelStatus = actualStatus;
        p4->route        = task1::toDisplay(truth->route);
        p4->lastUpdated  = toTeamDateTime(truth->lastUpdated);
    }

    const Parcel* existingBST = g_task5Tree.search(canonPID);
    if (existingBST != NULL) {
        Parcel updated = *existingBST;
        if (isValidStatus(actualStatus)) updated.status = actualStatus;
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

// ---- Task 4 owns the activity history. Changes made inside the Task 1 and Task 3 menus are logged here by
// comparing the records before and after the menu (those menus do not know about Task 4).
string askStaffForLog(const char* what) {
    string staff;
    while (true) {
        if (!task2::promptLine(string("  Staff ID for the ") + what + " (ST01-ST30): ", staff)) return "";   // input ended: no Staff ID
        staff = task2::toUpperStr(task2::trimStr(staff));
        if (task2::isValidStaffID(staff)) return staff;
        cout << "  [ERROR] Invalid Staff ID. Enter ST01 to ST30.\n";
    }
}

// Requests that Task 2 closed (and resources Task 3 freed) because a parcel reached a final status in Task 1.
// reconcileTask2WithTask1 fills this list; logTask1Changes puts the request and resource into the parcel's activity.
struct ClosedByTask1 {
    string parcelId, requestId, resourceId, previousRequest, newRequest;
};
const int MAX_CLOSED_BY_TASK1 = 64;
ClosedByTask1 g_closedByTask1[MAX_CLOSED_BY_TASK1];
int g_closedByTask1Count = 0;

const ClosedByTask1* closureForParcel(const string& parcelId) {
    for (int i = 0; i < g_closedByTask1Count; ++i) {
        if (g_closedByTask1[i].parcelId == parcelId) return &g_closedByTask1[i];
    }
    return NULL;
}

struct Task1Snapshot {
    string* ids;
    string* status;
    string* detail;   // name, recipient, company, type, arrival: to notice a Parcel Update
    int count;
    Task1Snapshot() : ids(NULL), status(NULL), detail(NULL), count(0) {}
    ~Task1Snapshot() { delete[] ids; delete[] status; delete[] detail; }
private:
    Task1Snapshot(const Task1Snapshot&);
    Task1Snapshot& operator=(const Task1Snapshot&);
};

string parcelDetailText(const task1::Parcel& p) {
    return p.recipientName + "|" + p.recipientId + "|" + p.deliveryCompany + "|" + task1::toDisplay(p.type) + "|" + p.arrivalDateTime;
}

// The brief's activity names: collection, cancellation and return get their own type.
string activityTypeForStatus(const string& newStatus) {
    if (newStatus == "Collected") return "Collection Confirmation";
    if (newStatus == "Cancelled") return "Cancellation";
    if (newStatus == "Returned")  return "Return Processing";
    return "Status Change";
}

void snapshotTask1(Task1Snapshot& snap) {
    task1::ParcelList all = task1::sharedParcelService().allParcels();
    snap.count = all.count;
    snap.ids = new string[all.count];
    snap.status = new string[all.count];
    snap.detail = new string[all.count];
    for (int i = 0; i < all.count; ++i) {
        snap.ids[i] = all.items[i]->parcelId;
        snap.status[i] = task1::toDisplay(all.items[i]->status);
        snap.detail[i] = parcelDetailText(*all.items[i]);
    }
}

int indexInSnapshot(const Task1Snapshot& snap, const string& id) {
    for (int i = 0; i < snap.count; ++i) {
        if (snap.ids[i] == id) return i;
    }
    return -1;
}

void logTask1Changes(const Task1Snapshot& before) {
    task1::ParcelList after = task1::sharedParcelService().allParcels();
    int changes = 0;
    for (int i = 0; i < after.count; ++i) {
        int b = indexInSnapshot(before, after.items[i]->parcelId);
        if (b < 0 || before.status[b] != task1::toDisplay(after.items[i]->status) ||
            before.detail[b] != parcelDetailText(*after.items[i])) ++changes;
    }
    for (int i = 0; i < before.count; ++i) {
        if (task1::sharedParcelService().findById(before.ids[i]) == NULL) ++changes;
    }
    if (changes == 0) return;
    string staff = askStaffForLog("changes just made in Task 1");
    if (staff.empty()) { cout << "  [WARN] No Staff ID entered: these changes were not logged.\n"; return; }
    for (int i = 0; i < after.count; ++i) {
        const task1::Parcel& p = *after.items[i];
        string now = task1::toDisplay(p.status);
        int b = indexInSnapshot(before, p.parcelId);
        if (b < 0) {
            task2::syncTask2RecordActivity(p.parcelId, "", "", "Parcel Registration", staff,
                "", now, "", "", "", "", "New parcel registered at delivery centre", false);
        } else if (before.status[b] != now) {
            const ClosedByTask1* closed = closureForParcel(p.parcelId);
            if (closed != NULL) {
                // The request and the resource changed with the parcel: one activity records all three.
                task2::syncTask2RecordActivity(p.parcelId, closed->requestId, closed->resourceId, activityTypeForStatus(now), staff,
                    before.status[b], now, closed->previousRequest, closed->newRequest,
                    closed->resourceId.empty() ? "" : "Occupied", closed->resourceId.empty() ? "" : "Available",
                    "Parcel status changed in Task 1; request " + closed->requestId + " closed", false);
            } else {
                task2::syncTask2RecordActivity(p.parcelId, "", "", activityTypeForStatus(now), staff,
                    before.status[b], now, "", "", "", "", "Parcel status changed in Task 1", true);
            }
        } else if (before.detail[b] != parcelDetailText(p)) {
            task2::syncTask2RecordActivity(p.parcelId, "", "", "Parcel Update", staff,
                now, now, "", "", "", "", "Parcel details updated", false);
        }
    }
    for (int i = 0; i < before.count; ++i) {
        if (task1::sharedParcelService().findById(before.ids[i]) == NULL) {
            task2::syncTask2RecordActivity(before.ids[i], "", "", "Parcel Removal", staff,
                before.status[i], "", "", "", "", "", "Parcel record removed in Task 1", false);
        }
    }
}

int indexInTask3Snapshot(const Task3Snapshot& snap, const string& id) {
    for (int i = 0; i < snap.count; ++i) {
        if (snap.ids[i] == id) return i;
    }
    return -1;
}

void logTask3Changes(const Task3Snapshot& before) {
    const task3::ResourceCircularQueue& queue = g_task3Manager.getQueue();
    // A release whose request Task 2 just completed is already logged by Task 2: skip it here.
    int changes = 0;
    for (int i = 0; i < queue.size(); ++i) {
        const task3::Resource* r = queue.at(i);
        int b = indexInTask3Snapshot(before, r->resourceId);
        if (b < 0 || before.status[b] != r->status || before.parcel[b] != r->currentParcelId) ++changes;
    }
    for (int i = 0; i < before.count; ++i) {
        if (g_task3Manager.findById(before.ids[i]) == NULL) ++changes;
    }
    if (changes == 0) return;
    string staff = askStaffForLog("changes just made in Task 3");
    if (staff.empty()) { cout << "  [WARN] No Staff ID entered: these changes were not logged.\n"; return; }
    for (int i = 0; i < queue.size(); ++i) {
        const task3::Resource* r = queue.at(i);
        int b = indexInTask3Snapshot(before, r->resourceId);
        if (b < 0) {
            task2::syncTask2RecordActivity("", "", r->resourceId, "Resource Registration", staff,
                "", "", "", "", "", task3::toText(r->status), "Resource " + r->resourceId + " registered in Task 3", false);
            continue;
        }
        if (before.status[b] == r->status && before.parcel[b] == r->currentParcelId) continue;
        bool occupied = r->status == task3::ResourceStatus::Occupied;
        string parcel  = occupied ? r->currentParcelId  : before.parcel[b];
        string request = occupied ? r->currentRequestId : before.request[b];
        if (!occupied && !request.empty()) {
            task2::ServiceRequestRecord* req = g_task2Manager.findRequestById(request);
            if (req != NULL && req->requestStatus == "Completed") continue;   // Task 2 logged it
        }
        task2::syncTask2RecordActivity(parcel, request, r->resourceId,
            occupied ? "Resource Assignment" : "Status Change", staff, "", "", "", "",
            task3::toText(before.status[b]), task3::toText(r->status),
            "Resource " + r->resourceId + ": " + task3::toText(before.status[b]) + " -> " + task3::toText(r->status) +
                (parcel.empty() ? string("") : " (parcel " + parcel + ")"), true);
    }
    for (int i = 0; i < before.count; ++i) {
        if (g_task3Manager.findById(before.ids[i]) == NULL) {
            task2::syncTask2RecordActivity("", "", before.ids[i], "Resource Removal", staff,
                "", "", "", "", task3::toText(before.status[i]), "", "Resource " + before.ids[i] + " removed in Task 3", false);
        }
    }
}

// When a parcel reaches a final status in Task 1 (Collected, Returned, Missing, Cancelled), its active service
// request has nothing left to do: Task 2 closes it and Task 3 frees the resource that was handling it.
void reconcileTask2WithTask1() {
    g_closedByTask1Count = 0;
    bool changed = false;
    for (task2::RequestNodeType* n = g_task2Manager.getMasterHead(); n != NULL; n = n->link) {
        task2::ServiceRequestRecord& r = n->info;
        if (r.requestStatus != "Pending" && r.requestStatus != "Processing") continue;
        const task1::Parcel* parcel = task1::sharedParcelService().findById(toCanonicalParcelID(r.parcelID));
        if (parcel == NULL) continue;
        string status = task1::toDisplay(parcel->status);
        string target;
        if (status == "Collected")      target = (r.requestStatus == "Processing") ? "Completed" : "Cancelled";
        else if (status == "Returned")  target = (r.requestStatus == "Processing") ? "Returned" : "Cancelled";
        else if (status == "Missing" || status == "Cancelled") target = "Cancelled";
        else continue;
        task3::Resource* holder = g_task3Manager.findByRequest(r.requestID);
        if (holder == NULL) holder = g_task3Manager.findByParcel(toCanonicalParcelID(r.parcelID));
        string freed;
        if (holder != NULL) {
            freed = holder->resourceId;
            g_task3Manager.releaseResource(freed);
        }
        string previous = r.requestStatus;
        task2::Task2Result done = g_task2Manager.applyRequestStatusChange(r.requestID, target);
        if (done.ok) {
            if (g_closedByTask1Count < MAX_CLOSED_BY_TASK1) {
                ClosedByTask1& c = g_closedByTask1[g_closedByTask1Count++];
                c.parcelId = toCanonicalParcelID(r.parcelID);
                c.requestId = r.requestID;
                c.resourceId = freed;
                c.previousRequest = previous;
                c.newRequest = target;
            }
            cout << "  [Task 2] " << r.requestID << ": " << previous << " -> " << target << " (parcel " << r.parcelID
                 << " is " << status << " in Task 1)" << (freed.empty() ? "" : "; " + freed + " released in Task 3") << ".\n";
            changed = true;
        }
    }
    if (changed) {
        g_task2Manager.saveToCSV();
        saveTask3Resources();
    }
}

// Option 1 of the main menu: the real Task 1 menu, working on the shared Task 1 service (it loads
// Parcels.csv on entry and saves on every change). Afterwards the other modules are refreshed from it.
void runIntegratedTask1Bridge() {
    Task1Snapshot before;
    snapshotTask1(before);
    task1::runTask1Module();
    reconcileTask2WithTask1();
    logTask1Changes(before);
    afterParcelOwnerChanged();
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
    g_task2Manager.rebuildActiveStructures();
    cout << "  [Task 2] Service Request Management   : " << totalRequests << " total requests | "
         << g_task2Manager.getPendingPriorityQueue().size() << " Pending in Priority Queue | "
         << g_task2Manager.getNormalActiveQueue().size() << " Pending in Normal Active Queue\n";
    if (g_task2Manager.nextPendingRequest() != NULL) {
        const task2::ServiceRequestRecord* top = g_task2Manager.nextPendingRequest();
        cout << "           -> Next Pending Request      : " << top->requestID << " (Parcel "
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
         << " parcels indexed in Self-Balancing AVL Tree"
         << " (Tree Height: " << g_task5Tree.height() << ")\n";
    cout << "====================================================================================================\n";
}

} // namespace integration

// Task 3 asks Task 1 and Task 2 whether a job is real before it gives it to a resource.
namespace task3 {
string externalJobCheck(const string& parcelId, const string& requestId) {
    const task1::Parcel* parcel = task1::sharedParcelService().findById(parcelId);
    if (parcel == NULL) return "Parcel " + parcelId + " is not registered in Task 1.";
    task1::ParcelStatus st = parcel->status;
    if (st == task1::ParcelStatus::Collected || st == task1::ParcelStatus::Returned ||
        st == task1::ParcelStatus::Missing || st == task1::ParcelStatus::Cancelled) {
        return "Parcel " + parcelId + " is already " + task1::toDisplay(st) + " (completed); it needs no resource.";
    }
    if (!requestId.empty()) {
        task2::ServiceRequestRecord* req = integration::g_task2Manager.findRequestById(requestId);
        if (req == NULL) return "Service request " + requestId + " does not exist in Task 2.";
        if (!task2::sameParcelID(req->parcelID, parcelId))
            return "Service request " + requestId + " belongs to parcel " + req->parcelID + ", not " + parcelId + ".";
        if (req->requestStatus != "Pending" && req->requestStatus != "Processing")
            return "Service request " + requestId + " is " + req->requestStatus + "; only Pending or Processing requests can be assigned.";
    }
    return "";
}
}  // namespace task3

// Task 5's insert / update / delete go through Task 1, which owns the parcel records. Each hook returns false
// with Task 1's reason when it refuses (then nothing has changed). On success the parcel is filled in with what
// Task 1 stored (it tidies names and may set the arrival), so Task 5's tree matches Task 1.
static bool task1TypeFromText(const string& text, task1::ParcelType& out) {
    for (int i = 0; i < 5; ++i) {
        task1::ParcelType t = static_cast<task1::ParcelType>(i);
        if (task1::toDisplay(t) == text) { out = t; return true; }
    }
    return false;
}

static void fillTask5ParcelFromTask1(Parcel& p, const task1::Parcel& src) {
    p.recipientID     = src.recipientId;
    p.recipientName   = src.recipientName;
    p.deliveryCompany = src.deliveryCompany;
    p.parcelType      = task1::toDisplay(src.type);
    p.arrivalDateTime = integration::toTeamDateTime(src.arrivalDateTime);
    p.status          = task1::toDisplay(src.status);
}

bool ownerInsertParcel(Parcel& p, string& message) {
    task1::NewParcelInput in;
    in.parcelId = p.parcelID;
    in.recipientId = p.recipientID;
    in.recipientName = p.recipientName;
    in.deliveryCompany = p.deliveryCompany;
    if (!task1TypeFromText(p.parcelType, in.type)) { message = "[Task 1] Unknown parcel type."; return false; }
    in.arrivalDateTime = p.arrivalDateTime;
    const task1::Parcel* created = NULL;
    task1::OpResult r = task1::sharedParcelService().registerParcel(in, created);
    if (!r.ok || created == NULL) { message = "[Task 1] " + r.message; return false; }
    task1::saveSharedParcels();
    fillTask5ParcelFromTask1(p, *created);
    message = "";
    return true;
}

bool ownerUpdateParcel(const string& oldID, Parcel& p, string& message) {
    if (p.parcelID != oldID) { message = "[Task 1] The Parcel ID cannot be changed."; return false; }
    task1::ParcelEdit edit;
    edit.setName = edit.setRecipientId = edit.setCompany = edit.setType = edit.setArrival = true;
    edit.name = p.recipientName;
    edit.recipientId = p.recipientID;
    edit.company = p.deliveryCompany;
    if (!task1TypeFromText(p.parcelType, edit.type)) { message = "[Task 1] Unknown parcel type."; return false; }
    edit.arrival = p.arrivalDateTime;
    task1::ParcelService& owner = task1::sharedParcelService();
    task1::OpResult r = owner.updateParcelDetails(oldID, edit);
    if (!r.ok) { message = "[Task 1] " + r.message; return false; }
    task1::saveSharedParcels();
    const task1::Parcel* now = owner.findById(oldID);
    if (now != NULL) fillTask5ParcelFromTask1(p, *now);
    message = "";
    return true;
}

bool ownerDeleteParcel(const string& parcelID, string& message) {
    // Refuse while a Task 2 service request still refers to this parcel (it would be left orphaned).
    for (task2::RequestNodeType* n = integration::g_task2Manager.getMasterHead(); n != NULL; n = n->link) {
        if (task2::sameParcelID(n->info.parcelID, parcelID)) {
            message = "[Task 2] Service request " + n->info.requestID + " still refers to this parcel; it cannot be deleted.";
            return false;
        }
    }
    task1::ParcelService& owner = task1::sharedParcelService();
    task1::OpResult check = owner.canRemove(parcelID);
    if (!check.ok) { message = "[Task 1] " + check.message; return false; }
    task1::OpResult r = owner.removeRecord(parcelID);
    if (!r.ok) { message = "[Task 1] " + r.message; return false; }
    task1::saveSharedParcels();
    message = "";
    return true;
}

// Task 4's manual "record activity": the three status changes go through the modules that own the records,
// so every owner's rules still apply. The checks that need no change come first; the resource (the one step
// that can still be refused) is done before the request and the parcel.
namespace task4_module {

bool ownerApplyChanges(const string& parcelID, const string& newParcelStatus,
                       const string& requestID, const string& newRequestStatus,
                       const string& resourceID, const string& newResourceStatus,
                       const string& resolutionReason, string& message) {
    using namespace integration;
    string canonPID = toCanonicalParcelID(parcelID);
    task1::ParcelService& owner = task1::sharedParcelService();

    task1::ParcelStatus target = task1::ParcelStatus::Pending;
    bool known = false;
    for (int i = 0; i < task1::PARCEL_STATUS_COUNT; ++i) {
        if (task1::toDisplay(static_cast<task1::ParcelStatus>(i)) == newParcelStatus) {
            target = static_cast<task1::ParcelStatus>(i);
            known = true;
        }
    }
    if (!known) { message = "Unknown parcel status '" + newParcelStatus + "'."; return false; }
    task1::OpResult parcelCheck = owner.checkStatusChange(canonPID, target);
    if (!parcelCheck.ok) { message = "[Task 1] " + parcelCheck.message; return false; }

    bool changeRequest = !requestID.empty() && !newRequestStatus.empty();
    if (changeRequest) {
        string why = g_task2Manager.checkRequestStatusChange(
            requestID, newRequestStatus
        );

        if (!why.empty()) {
            message = "[Task 2] " + why;
            return false;
        }

        // Validate resolution reason before changing any other module.
        if ((newRequestStatus == "Cancelled" ||
            newRequestStatus == "Returned") &&
            task2::trimStr(resolutionReason).empty()) {

            message = "[Task 2] A resolution reason is required.";
            return false;
        }
    }

    if (!resourceID.empty() && !newResourceStatus.empty()) {
        task3::Resource* res = g_task3Manager.findById(resourceID);
        if (res == NULL) { message = "[Task 3] Invalid Resource ID: " + resourceID + " does not exist."; return false; }
        task3::ResourceStatus want = task3::ResourceStatus::Available;
        bool wantKnown = false;
        for (int i = 0; i < 4; ++i) {
            if (task3::toText(static_cast<task3::ResourceStatus>(i)) == newResourceStatus) {
                want = static_cast<task3::ResourceStatus>(i);
                wantKnown = true;
            }
        }
        if (!wantKnown) { message = "[Task 3] Unknown resource status '" + newResourceStatus + "'."; return false; }
        if (res->status != want) {
            task3::OpResult done = (want == task3::ResourceStatus::Occupied)
                ? g_task3Manager.assignToChosen(res->resourceId, canonPID, requestID,
                                                serviceForResourceRow(requestID, res->type))
                : g_task3Manager.updateStatus(res->resourceId, want);
            if (!done.ok) { message = "[Task 3] " + done.message; return false; }
        }
    }

    if (changeRequest) {
        task2::Task2Result done = g_task2Manager.applyRequestStatusChange(
                requestID,
                newRequestStatus,
                resolutionReason
            );
        if (!done.ok) { message = "[Task 2] " + done.message; return false; }
    }
    task1::OpResult changed = owner.changeStatus(canonPID, target, "");
    if (!changed.ok) { message = "[Task 1] " + changed.message; return false; }

    // Each owner saves its own file. Task 4's own lists are NOT rebuilt here: its menu is holding pointers into them.
    task1::saveSharedParcels();
    g_task2Manager.saveToCSV();
    g_task3Manager.saveToCSV("Resources.csv");
    refreshTask2Parcels();
    syncParcelsIntoTask5BST();
    message = "";
    return true;
}

// Task 4's undo: each owner puts its own record back (the owners' tables are not asked: the change being undone
// was legal). All three are checked first, then all three are changed, so an undo is all or nothing.
bool ownerRestoreChanges(const string& parcelID, const string& newParcelStatus, const string& previousParcelStatus,
                         const string& requestID, const string& newRequestStatus, const string& previousRequestStatus,
                         const string& resourceID, const string& newResourceStatus, const string& previousResourceStatus,
                         string& message) {
    using namespace integration;
    task1::ParcelService& owner = task1::sharedParcelService();
    string canonPID = toCanonicalParcelID(parcelID);

    bool doParcel = !parcelID.empty() && !newParcelStatus.empty() && !previousParcelStatus.empty();
    bool doRequest = !requestID.empty() && !newRequestStatus.empty() && !previousRequestStatus.empty();
    bool doResource = !resourceID.empty() && !newResourceStatus.empty() && !previousResourceStatus.empty();

    task1::ParcelStatus pNow = task1::ParcelStatus::Pending, pBefore = task1::ParcelStatus::Pending;
    if (doParcel) {
        bool a = false, b = false;
        for (int i = 0; i < task1::PARCEL_STATUS_COUNT; ++i) {
            task1::ParcelStatus st = static_cast<task1::ParcelStatus>(i);
            if (task1::toDisplay(st) == newParcelStatus) { pNow = st; a = true; }
            if (task1::toDisplay(st) == previousParcelStatus) { pBefore = st; b = true; }
        }
        if (!a || !b) { message = "Unknown parcel status in this activity."; return false; }
    }
    task3::ResourceStatus rNow = task3::ResourceStatus::Available, rBefore = task3::ResourceStatus::Available;
    task3::Resource* res = NULL;
    task3::ServiceType service = task3::ServiceType::RecipientCollection;
    string jobParcel = canonPID, jobRequest = requestID;
    if (doResource) {
        res = g_task3Manager.findById(resourceID);
        if (res == NULL) { message = "[Task 3] Invalid Resource ID: " + resourceID + " does not exist."; return false; }
        bool a = false, b = false;
        for (int i = 0; i < 4; ++i) {
            task3::ResourceStatus st = static_cast<task3::ResourceStatus>(i);
            if (task3::toText(st) == newResourceStatus) { rNow = st; a = true; }
            if (task3::toText(st) == previousResourceStatus) { rBefore = st; b = true; }
        }
        if (!a || !b) { message = "[Task 3] Unknown resource status in this activity."; return false; }
        service = serviceForResourceRow(requestID, res->type);
        if (jobParcel.empty() && !requestID.empty()) {
            task2::ServiceRequestRecord* req = g_task2Manager.findRequestById(requestID);
            if (req != NULL) jobParcel = toCanonicalParcelID(req->parcelID);
        }
    }

    for (int apply = 0; apply < 2; ++apply) {
        bool on = apply == 1;
        if (doResource) {
            task3::OpResult r = g_task3Manager.restoreStatus(res->resourceId, rNow, rBefore, jobParcel, jobRequest,
                                                             service, on);
            if (!r.ok) { message = "[Task 3] " + r.message; return false; }
        }
        if (doRequest) {
            task2::Task2Result r = g_task2Manager.restoreRequestStatus(requestID, newRequestStatus,
                                                                       previousRequestStatus, resourceID, on);
            if (!r.ok) { message = "[Task 2] " + r.message; return false; }
        }
        if (doParcel) {
            task1::OpResult r = owner.restoreStatus(canonPID, pNow, pBefore, on);
            if (!r.ok) { message = "[Task 1] " + r.message; return false; }
        }
    }

    // Each owner saves its own file. Task 4's own lists are NOT rebuilt here: its menu is holding pointers into them.
    task1::saveSharedParcels();
    g_task2Manager.saveToCSV();
    g_task3Manager.saveToCSV("Resources.csv");
    refreshTask2Parcels();
    syncParcelsIntoTask5BST();
    message = "";
    return true;
}

}  // namespace task4_module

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

    // Task 1 owns the parcel records (Parcels.csv); the other modules read them from Task 1.
    g_task2Manager.setParcelsManagedExternally(true);
    task4_module::externalOwners = true;   // Task 4 only writes ParcelActivities.csv
    task1::OpResult parcelLoad = task1::loadSharedParcels();
    if (!parcelLoad.ok) {
        std::cout << "[Task 1] " << parcelLoad.message << "\n";
    }
    if (!g_task2Manager.loadFromCSV("Parcels.csv", "ServiceRequests.csv")) {
        std::cout << "[Notice] ServiceRequests.csv not found in working directory; starting with no service requests.\n";
    }
    refreshTask2Parcels();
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
            if (g_task4Loaded) {
                task4_module::saveActivities();
            }
            g_task2Manager.saveToCSV();
            task1::saveSharedParcels();
            saveTask3Resources();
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
                {
                    Task3Snapshot before;
                    snapshotTask3(before);
                    task3::runTask3Module(g_task3Manager);
                    reconcileTask2WithTask3(before);
                    saveTask3Resources();
                    logTask3Changes(before);
                }
                break;
            case 4:
                g_task2Manager.saveToCSV();
                task1::saveSharedParcels();   // Task 4 reads Parcels.csv from disk
                saveTask3Resources();         // ... and Resources.csv
                task4_module::freeAllRecords();
                while (!task4_module::undoStack.isEmpty()) task4_module::undoStack.pop();
                task4_module::activityHead = task4_module::activityTail = NULL;
                g_task4Loaded = false;
                task4_module::runTask4Standalone();
                task1::loadSharedParcels();   // Task 4 may have edited Parcels.csv: Task 1 reads it back
                g_task3Manager.clearAll();    // ... and Resources.csv: Task 3 reads it back
                initTask3ResourcesFromCSV();
                g_task2Manager.loadFromCSV("Parcels.csv", "ServiceRequests.csv");
                ensureTask4MemoryLoaded();
                afterParcelOwnerChanged();
                break;
            case 5: {
                Task1Snapshot before;
                snapshotTask1(before);
                runTask5Menu(g_task5Tree);     // inserts, updates and deletes go through Task 1
                logTask1Changes(before);
                refreshTask2Parcels();
                refreshTask4Parcels();
                break;
            }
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