// =============================================================================
// FILE: Task 2/ServiceExecutionQueue.hpp
// TASK 2: Normal Active FIFO Queue and Service Request Manager
// Master request records are authoritative. Both active queues contain Pending
// requests only; Processing and historical requests remain in the master list.
// =============================================================================
#ifndef SERVICE_EXECUTION_QUEUE_HPP
#define SERVICE_EXECUTION_QUEUE_HPP

#include <fstream>
#include <sstream>
#include <cstdio>
#include <ctime>
#include <iomanip>
#include "ServicePriorityQueue.hpp"

namespace task2 {

// Cross-module synchronisation hooks (implemented in main.cpp in integrated build).
string syncTask2AssignResource(const string& parcelID, const string& requestID,
                               const string& serviceType, string& outNote);
bool syncTask2ReleaseResource(const string& parcelID, const string& requestID,
                              string& outReleasedResID, string& outNote);
void syncTask2UpdateParcel(const string& parcelID, const string& newParcelStatus,
                           const string& serviceType);
void syncTask2RecordActivity(const string& parcelID, const string& requestID,
                             const string& resourceID, const string& activityType,
                             const string& staffID, const string& prevParcelStatus,
                             const string& newParcelStatus, const string& prevReqStatus,
                             const string& newReqStatus, const string& prevResStatus,
                             const string& newResStatus, const string& description,
                             bool reversible);

#ifndef INTEGRATED_SYSTEM_BUILD
inline string syncTask2AssignResource(const string&, const string&, const string&, string& n) { n = ""; return ""; }
inline bool syncTask2ReleaseResource(const string&, const string&, string&, string&) { return false; }
inline void syncTask2UpdateParcel(const string&, const string&, const string&) {}
inline void syncTask2RecordActivity(const string&, const string&, const string&, const string&, const string&,
                                    const string&, const string&, const string&, const string&, const string&,
                                    const string&, const string&, bool) {}
#endif

inline string csvEscape(const string& value) {
    if (value.find(',') == string::npos && value.find('"') == string::npos &&
        value.find('\n') == string::npos && value.find('\r') == string::npos) return value;
    string out = "\"";
    for (size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '"') out += "\"\"";
        else out += value[i];
    }
    return out + "\"";
}

inline void parseCSV(const string& line, string fields[], int maxFields, int& count) {
    count = 0; string current; bool quoted = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '"') {
            if (quoted && i + 1 < line.size() && line[i + 1] == '"') {
                current += '"'; ++i;
            } else quoted = !quoted;
        } else if (c == ',' && !quoted) {
            if (count < maxFields) fields[count++] = current;
            current.clear();
        } else if (c != '\r') current += c;
    }
    if (count < maxFields) fields[count++] = current;
}

// =============================================================================
// NORMAL ACTIVE QUEUE: Singly linked FIFO, containing Pending requests below 45.
// =============================================================================
struct QueueNodeType { ServiceRequestRecord info; QueueNodeType* link; };

class ServiceExecutionQueue {
public:
    QueueNodeType* queueFront;
    QueueNodeType* queueRear;
    int count;

    ServiceExecutionQueue() : queueFront(NULL), queueRear(NULL), count(0) {}
    ~ServiceExecutionQueue() { clear(); }
    bool isEmpty() const { return count == 0; }
    int size() const { return count; }
    void clear() {
        while (queueFront != NULL) {
            QueueNodeType* next = queueFront->link;
            delete queueFront; queueFront = next;
        }
        queueRear = NULL; count = 0;
    }
    void addQueue(const ServiceRequestRecord& record) {
        QueueNodeType* n = new QueueNodeType; n->info = record; n->link = NULL;
        if (queueRear == NULL) queueFront = queueRear = n;
        else { queueRear->link = n; queueRear = n; }
        ++count;
    }
    bool deleteQueue(ServiceRequestRecord& out) {
        if (queueFront == NULL) return false;
        QueueNodeType* n = queueFront; out = n->info; queueFront = n->link;
        if (queueFront == NULL) queueRear = NULL;
        delete n; --count; return true;
    }
    const ServiceRequestRecord* peekFront() const {
        return queueFront ? &queueFront->info : NULL;
    }
    bool removeById(const string& id, ServiceRequestRecord& out) {
        QueueNodeType* prev = NULL; QueueNodeType* cur = queueFront;
        while (cur != NULL) {
            if (toUpperStr(cur->info.requestID) == toUpperStr(trimStr(id))) {
                out = cur->info;
                if (prev == NULL) queueFront = cur->link; else prev->link = cur->link;
                if (cur == queueRear) queueRear = prev;
                delete cur; --count; return true;
            }
            prev = cur; cur = cur->link;
        }
        return false;
    }
    void displayQueue() const {
        cout << "\n=== NORMAL ACTIVE QUEUE (PENDING, SCORE < 45, FIFO) ===\n";
        if (isEmpty()) { cout << "  [Empty] No Pending requests in the Normal Active Queue.\n"; return; }
        cout << left << setw(6) << "FIFO" << setw(10) << "Req ID" << setw(9) << "Parcel"
             << setw(22) << "Recipient" << setw(22) << "Service" << setw(7) << "Score"
             << setw(18) << "Request Time" << "Details\n" << string(115, '-') << "\n";
        int pos = 1;
        for (QueueNodeType* n = queueFront; n; n = n->link) {
            const ServiceRequestRecord& r = n->info;
            cout << left << setw(6) << pos++ << setw(10) << r.requestID << setw(9) << r.parcelID
                 << setw(22) << fitCol(r.recipientName, 20) << setw(22) << fitCol(r.serviceType, 20)
                 << setw(7) << r.priorityScore << setw(18) << r.requestDateTime
                 << fitCol(r.requestDetails, 28) << "\n";
        }
    }
};

// =============================================================================
// SERVICE REQUEST MANAGER
// =============================================================================
class ServiceRequestManager {
private:
    ServicePriorityQueue pendingPQ;
    ServiceExecutionQueue normalActiveQueue;
    RequestNodeType* head;
    RequestNodeType* tail;
    int size;
    ParcelNodeType* parcelHead;
    ParcelNodeType* parcelTail;
    int parcelSize;
    int nextReqNumber;
    int nextArrivalSeq;
    string activeParcelCsvPath;
    string activeRequestCsvPath;
    bool parcelsExternal;   // true in the integrated system: Task 1 owns the parcels, Task 2 only mirrors them

    static bool parseLocalTimestamp(const string& value, tm& result) {
        int y, mo, d, h, mi;
        if (sscanf(value.c_str(), "%d-%d-%d %d:%d", &y, &mo, &d, &h, &mi) != 5) return false;
        result = tm(); result.tm_year = y - 1900; result.tm_mon = mo - 1;
        result.tm_mday = d; result.tm_hour = h; result.tm_min = mi; result.tm_isdst = -1;
        return true;
    }
    static double elapsedHours(const string& from, const string& to) {
        tm a, b;
        if (!parseLocalTimestamp(from, a) || !parseLocalTimestamp(to, b)) return 0.0;
        time_t ta = mktime(&a), tb = mktime(&b);
        if (ta == (time_t)-1 || tb == (time_t)-1 || tb < ta) return 0.0;
        return difftime(tb, ta) / 3600.0;
    }
    static bool overnightEligible(const string& requestDateTime, const string& now) {
        if (requestDateTime.size() < 10 || now.size() < 16) return false;
        // The request joins the next morning batch at 06:00 on a later calendar day.
        return requestDateTime.substr(0, 10) < now.substr(0, 10) && now.substr(11, 5) >= "06:00";
    }
    static int waitingTimeBonus(const string& requestDateTime, const string& now, bool& carryOver) {
        carryOver = overnightEligible(requestDateTime, now);
        if (carryOver) return 40;
        double hours = elapsedHours(requestDateTime, now);
        if (hours >= 12.0) return 30;
        if (hours >= 6.0) return 15;
        return 0;
    }
    static string parcelStatusForProcessing(const string& serviceType) {
        if (serviceType == "Recipient Collection") return "Ready for Collection";
        if (serviceType == "Campus Delivery" || serviceType == "Re-delivery") return "Out for Delivery";
        return "Processing";
    }
    static string parcelStatusForCompletion(const string& serviceType) {
        // Task 1 uses Collected for both recipient hand-over and successful delivery.
        // Special Handling is complete when it is ready for the recipient to collect.
        if (serviceType == "Recipient Collection") return "Collected";
        if (serviceType == "Campus Delivery") return "Collected";
        if (serviceType == "Re-delivery") return "Collected";
        if (serviceType == "Special Handling") return "Ready for Collection";
        // Return to Sender is finalised by returnServiceRequest(), not completion.
        return "Processing";
    }
    void printHistoricalRecursive(RequestNodeType* cur, int& shown) const {
        if (!cur) return;
        printHistoricalRecursive(cur->link, shown);
        const ServiceRequestRecord& r = cur->info;
        if (r.requestStatus == "Completed" || r.requestStatus == "Cancelled" || r.requestStatus == "Returned") {
            cout << "| " << left << setw(9) << r.requestID << " | " << setw(8) << r.parcelID
                 << " | " << setw(20) << fitCol(r.recipientName, 19) << " | "
                 << setw(21) << fitCol(r.serviceType, 20) << " | " << setw(11) << r.requestStatus
                 << " | " << setw(17) << r.requestDateTime << " | "
                 << fitCol(r.requestStatus == "Returned" ? r.returnReason :
                            (r.requestStatus == "Cancelled" ? r.cancelReason : r.requestDetails), 28) << " |\n";
            ++shown;
        }
    }
    void appendActivity(const ServiceRequestRecord& r, const string& activity,
                        const string& staff, const string& prevParcel, const string& nextParcel,
                        const string& prevReq, const string& nextReq, const string& resource,
                        const string& description, bool reversible) {
        syncTask2RecordActivity(r.parcelID, r.requestID, resource, activity,
            toUpperStr(trimStr(staff)),
            prevParcel, nextParcel, prevReq, nextReq,
            resource.empty() ? "" : (prevReq == "Processing" ? "Occupied" : "Available"),
            resource.empty() ? "" : (nextReq == "Processing" ? "Occupied" : "Available"),
            description, reversible);
    }

public:
    ServiceRequestManager()
        : head(NULL), tail(NULL), size(0), parcelHead(NULL), parcelTail(NULL),
          parcelSize(0), nextReqNumber(1), nextArrivalSeq(1),
          activeParcelCsvPath("Parcels.csv"), activeRequestCsvPath("ServiceRequests.csv"),
          parcelsExternal(false) {}
    ~ServiceRequestManager() { clearAll(); }

    void clearAll() {
        while (head) { RequestNodeType* n = head->link; delete head; head = n; }
        while (parcelHead) { ParcelNodeType* n = parcelHead->link; delete parcelHead; parcelHead = n; }
        tail = NULL; parcelTail = NULL; size = 0; parcelSize = 0;
        pendingPQ.clear(); normalActiveQueue.clear();
    }
    // Integrated system: Task 1 owns the parcel records and Parcels.csv. Task 2 then neither reads nor writes
    // that file; it keeps a read/update mirror of the parcels (refilled with insertParcelAtEnd).
    void setParcelsManagedExternally(bool value) { parcelsExternal = value; }
    void clearRequests() {
        while (head) { RequestNodeType* n = head->link; delete head; head = n; }
        tail = NULL; size = 0;
        pendingPQ.clear(); normalActiveQueue.clear();
    }
    void clearParcels() {
        while (parcelHead) { ParcelNodeType* n = parcelHead->link; delete parcelHead; parcelHead = n; }
        parcelTail = NULL; parcelSize = 0;
    }
    const ServicePriorityQueue& getPendingPriorityQueue() const { return pendingPQ; }
    // Kept under its original name for compatibility with main.cpp's dashboard.
    const ServiceExecutionQueue& getProcessingFIFOQueue() const { return normalActiveQueue; }
    const ServiceExecutionQueue& getNormalActiveQueue() const { return normalActiveQueue; }
    RequestNodeType* getMasterHead() const { return head; }
    ParcelNodeType* getParcelHead() const { return parcelHead; }
    int getMasterSize() const { return size; }
    int getParcelSize() const { return parcelSize; }

    void insertRequestAtEnd(const ServiceRequestRecord& r) {
        RequestNodeType* n = new RequestNodeType; n->info = r; n->link = NULL;
        if (!head) head = tail = n; else { tail->link = n; tail = n; }
        ++size;
    }
    void insertParcelAtEnd(const ParcelNodeType& p) {
        ParcelNodeType* n = new ParcelNodeType; *n = p; n->link = NULL;
        if (!parcelHead) parcelHead = parcelTail = n;
        else { parcelTail->link = n; parcelTail = n; }
        ++parcelSize;
    }
    ParcelNodeType* findParcelById(const string& id) const {
        for (ParcelNodeType* p = parcelHead; p; p = p->link)
            if (sameParcelID(p->parcelID, id)) return p;
        return NULL;
    }
    ServiceRequestRecord* findRequestById(const string& id) const {
        string target = toUpperStr(trimStr(id));
        for (RequestNodeType* n = head; n; n = n->link)
            if (toUpperStr(n->info.requestID) == target) return &n->info;
        return NULL;
    }
    // Duplicate policy: a parcel may have only one service request in its entire history.
    ServiceRequestRecord* findAnyRequestByParcel(const string& id) const {
        for (RequestNodeType* n = head; n; n = n->link)
            if (sameParcelID(n->info.parcelID, id)) return &n->info;
        return NULL;
    }
    ServiceRequestRecord* findActiveRequestByParcel(const string& id) const {
        for (RequestNodeType* n = head; n; n = n->link)
            if (sameParcelID(n->info.parcelID, id) &&
                (n->info.requestStatus == "Pending" || n->info.requestStatus == "Processing")) return &n->info;
        return NULL;
    }

    // Rebuild derived queues from the Master Request List. This is called before
    // queue displays/dispatch so 06:00 carry-over promotion works after restarts.
    void rebuildActiveStructures(const string& now = "") {
        pendingPQ.clear(); normalActiveQueue.clear();
        string effectiveNow = now.empty() ? currentLocalTimestamp() : now;
        for (RequestNodeType* n = head; n; n = n->link) {
            ServiceRequestRecord& r = n->info;
            ParcelNodeType* p = findParcelById(r.parcelID);
            if (r.requestStatus == "Pending") {
                bool carry = false;
                int waitBonus = waitingTimeBonus(r.requestDateTime, effectiveNow, carry);
                r.carryOver = carry;
                r.priorityScore = calculatePriorityScore(r.serviceType, r.urgencyType,
                    p ? p->parcelType : "Standard Parcel", waitBonus);
                if (r.priorityScore >= 45) pendingPQ.enqueue(r);
                else normalActiveQueue.addQueue(r);
            } else if (r.requestStatus == "Processing") {
                // Waiting-time bonuses stop once processing begins.
                r.carryOver = false;
                r.priorityScore = calculatePriorityScore(r.serviceType, r.urgencyType,
                    p ? p->parcelType : "Standard Parcel", 0);
            }
        }
    }

    bool loadFromCSV(const string& parcelPath = "Parcels.csv",
                     const string& requestPath = "ServiceRequests.csv") {
        if (parcelsExternal) clearRequests(); else clearAll();
        nextReqNumber = 1; nextArrivalSeq = 1;
        activeParcelCsvPath = parcelPath; activeRequestCsvPath = requestPath;
        string line, f[24]; int n = 0;
        if (!parcelsExternal) {
            ifstream pf(activeParcelCsvPath.c_str());
            if (!pf.is_open()) { activeParcelCsvPath = "../" + parcelPath; pf.open(activeParcelCsvPath.c_str()); }
            if (!pf.is_open()) return false;
            getline(pf, line);
            while (getline(pf, line)) {
                if (trimStr(line).empty()) continue;
                parseCSV(line, f, 24, n);
                if (n >= 10) {
                    ParcelNodeType p;
                    p.parcelID=f[0]; p.recipientID=f[1]; p.recipientName=f[2];
                    p.deliveryCompany=f[3]; p.parcelType=f[4];
                    p.arrivalDateTime=f[5]; p.parcelStatus=f[6]; p.route=f[7]; p.lastUpdated=f[8]; p.remarks=f[9]; p.link=NULL;
                    insertParcelAtEnd(p);
                }
            }
            pf.close();
        }

        ifstream rf(activeRequestCsvPath.c_str());
        if (!rf.is_open()) { activeRequestCsvPath = "../" + requestPath; rf.open(activeRequestCsvPath.c_str()); }
        if (!rf.is_open()) return false;
        getline(rf, line);
        while (getline(rf, line)) {
            if (trimStr(line).empty()) continue;
            parseCSV(line, f, 24, n);
            if (n < 9) continue;
            ServiceRequestRecord r;
            r.requestID=f[0]; r.parcelID=f[1]; r.recipientID=f[2]; r.recipientName=f[3]; r.serviceType=f[4];
            if (n >= 14 && f[5].size() >= 10 && isDigitCharT2(f[5][0]) && f[5][4] == '-') {
                // Task 4-compatible 14-column order: first 9 columns match original schema
                r.requestDateTime=f[5]; r.requestStatus=f[6]; r.requestDetails=f[7]; r.createdByStaffID=f[8];
                r.urgencyType=f[9]; r.returnReason=f[10]; r.cancelReason=f[11];
                r.assignedResourceID=f[12]; r.arrivalSeq=atoi(f[13].c_str());
            } else if (n >= 14) {
                r.urgencyType=f[5]; r.requestDateTime=f[6]; r.requestStatus=f[7]; r.requestDetails=f[8];
                r.returnReason=f[9]; r.cancelReason=f[10]; r.createdByStaffID=f[11];
                r.assignedResourceID=f[12]; r.arrivalSeq=atoi(f[13].c_str());
            } else {
                r.urgencyType="Normal"; r.requestDateTime=f[5]; r.requestStatus=f[6];
                r.requestDetails=f[7]; r.createdByStaffID=f[8]; r.arrivalSeq=nextArrivalSeq;
                string d=toUpperStr(r.requestDetails);
                if (d.find("URGENT") != string::npos || d.find("EMERGENCY") != string::npos) r.urgencyType="Emergency";
                else if (r.serviceType == "Re-delivery" || d.find("RETRY") != string::npos ||
                         d.find("SECOND DELIVERY") != string::npos) r.urgencyType="Scheduled / Retry";
            }
            if (r.arrivalSeq <= 0) r.arrivalSeq = nextArrivalSeq;
            if (r.arrivalSeq >= nextArrivalSeq) nextArrivalSeq = r.arrivalSeq + 1;
            if (r.requestID.size() > 3) {
                string suffix = r.requestID.substr(3);
                bool digits = !suffix.empty();
                for (size_t i=0; i<suffix.size(); ++i) if (!isDigitCharT2(suffix[i])) digits=false;
                if (digits) { int number=atoi(suffix.c_str()); if (number >= nextReqNumber) nextReqNumber=number+1; }
            }
            insertRequestAtEnd(r);
        }
        rf.close();
        rebuildActiveStructures();
        return true;
    }

    // Save ServiceRequests.csv using standard ofstream
    bool saveRequestsToCSV(const string& requestPath = "") const {
        string requestTarget = requestPath.empty() ? activeRequestCsvPath : requestPath;
        ofstream ro(requestTarget.c_str());
        if (!ro.is_open()) return false;
        ro << "RequestID,ParcelID,RecipientID,RecipientName,ServiceType,RequestDateTime,RequestStatus,RequestDetails,CreatedByStaffID,UrgencyType,ReturnReason,CancelReason,AssignedResourceID,ArrivalSeq\n";
        for (RequestNodeType* n=head; n; n=n->link) {
            const ServiceRequestRecord& r=n->info;
            ro << csvEscape(r.requestID) << ',' << csvEscape(r.parcelID) << ',' << csvEscape(r.recipientID) << ','
               << csvEscape(r.recipientName) << ',' << csvEscape(r.serviceType) << ',' << csvEscape(r.requestDateTime) << ','
               << csvEscape(r.requestStatus) << ',' << csvEscape(r.requestDetails) << ',' << csvEscape(r.createdByStaffID) << ','
               << csvEscape(r.urgencyType) << ',' << csvEscape(r.returnReason) << ',' << csvEscape(r.cancelReason) << ','
               << csvEscape(r.assignedResourceID) << ',' << r.arrivalSeq << '\n';
        }
        ro.close();
        return (bool)ro;
    }

    // Save Parcels.csv using standard ofstream
    bool saveParcelsToCSV(const string& parcelPath = "") const {
        if (parcelsExternal) return true;   // Task 1 writes Parcels.csv in integrated mode
        string parcelTarget = parcelPath.empty() ? activeParcelCsvPath : parcelPath;
        ofstream po(parcelTarget.c_str());
        if (!po.is_open()) return false;
        po << "ParcelID,RecipientID,RecipientName,DeliveryCompany,ParcelType,ArrivalDateTime,ParcelStatus,Route,LastUpdated,Remarks\n";
        for (ParcelNodeType* p=parcelHead; p; p=p->link) {
            po << csvEscape(p->parcelID) << ',' << csvEscape(p->recipientID) << ',' << csvEscape(p->recipientName) << ','
               << csvEscape(p->deliveryCompany) << ',' << csvEscape(p->parcelType) << ','
               << csvEscape(p->arrivalDateTime) << ',' << csvEscape(p->parcelStatus) << ','
               << csvEscape(p->route) << ',' << csvEscape(p->lastUpdated) << ','
               << csvEscape(p->remarks) << '\n';
        }
        po.close();
        return (bool)po;
    }

    bool saveToCSV(const string& parcelPath = "", const string& requestPath = "") const {
        return saveRequestsToCSV(requestPath) && saveParcelsToCSV(parcelPath);
    }

    bool saveTask2Data() const {
#ifdef INTEGRATED_SYSTEM_BUILD
        return saveRequestsToCSV();
#else
        return saveToCSV();
#endif
    }

    // Used by Task 4's manual "record activity": a request status may only move along Task 2's own paths
    // (Pending -> Processing / Cancelled, Processing -> Completed / Returned / Cancelled).
    // Returns "" when the change is allowed (or is no change), otherwise the reason it is refused.
    string checkRequestStatusChange(const string& requestID, const string& newStatus) const {
        ServiceRequestRecord* r = findRequestById(requestID);
        if (!r) return "Invalid Request ID.";
        if (r->requestStatus == newStatus) return "";
        bool allowed =
            (r->requestStatus == "Pending" && (newStatus == "Processing" || newStatus == "Cancelled")) ||
            (r->requestStatus == "Processing" &&
             (newStatus == "Completed" || newStatus == "Returned" || newStatus == "Cancelled"));
        if (!allowed)
            return "Request " + r->requestID + " cannot change from " + r->requestStatus + " to " + newStatus + ".";
        return "";
    }
    // Changes only the request itself (its parcel and resource are the other owners' business). Does not save.
    Task2Result applyRequestStatusChange(const string& requestID, const string& newStatus) {
        string why = checkRequestStatusChange(requestID, newStatus);
        if (!why.empty()) return {false, why};
        ServiceRequestRecord* r = findRequestById(requestID);
        if (r->requestStatus == newStatus) return {true, "Request " + r->requestID + " is already " + newStatus + "."};
        string previous = r->requestStatus;
        r->requestStatus = newStatus;
        if (newStatus == "Completed" || newStatus == "Returned" || newStatus == "Cancelled") r->assignedResourceID = "";
        rebuildActiveStructures();
        return {true, "Request " + r->requestID + ": " + previous + " -> " + newStatus + "."};
    }

    // Undo support (Task 4): puts the request back in an earlier status. The request must have `expectedNow`.
    // resourceID is the resource it had when it was Processing. apply = false only checks. Does not save.
    Task2Result restoreRequestStatus(const string& requestID, const string& expectedNow, const string& previous,
                                     const string& resourceID, bool apply) {
        ServiceRequestRecord* r = findRequestById(requestID);
        if (!r) return {false, "Invalid Request ID."};
        if (r->requestStatus != expectedNow)
            return {false, "Request " + r->requestID + " is now " + r->requestStatus + ", not " + expectedNow + "."};
        if (!(previous == "Pending" || previous == "Processing" || previous == "Completed" ||
              previous == "Returned" || previous == "Cancelled"))
            return {false, "Unknown request status '" + previous + "'."};
        if (!apply || previous == expectedNow) return {true, ""};
        r->requestStatus = previous;
        r->assignedResourceID = (previous == "Processing") ? resourceID : "";
        rebuildActiveStructures();
        return {true, "Request " + r->requestID + " restored to " + previous + "."};
    }

    Task2Result createServiceRequest(const string& parcelID, const string& recipientID,
        const string& recipientName, const string& serviceType, const string& urgencyType,
        const string& details, const string& staffID) {
        if (!isValidParcelIDFormat(parcelID)) return {false, "Invalid Parcel ID format."};
        ParcelNodeType* p=findParcelById(parcelID);
        if (!p) return {false, "Parcel ID does not exist in Parcels.csv."};
        ServiceRequestRecord* previousRequest = findAnyRequestByParcel(p->parcelID);
        if (previousRequest)
            return {false, "This parcel already has a service request in its history (" +
                previousRequest->requestID + ", status: " + previousRequest->requestStatus +
                "). A second request for the same parcel is not permitted."};
        if (p->parcelStatus == "Collected" || p->parcelStatus == "Returned" ||
            p->parcelStatus == "Cancelled" || p->parcelStatus == "Missing")
            return {false, "This parcel is already " + p->parcelStatus + " and cannot receive a new request."};
        if (!trimStr(recipientID).empty() && !sameRecipientID(recipientID,p->recipientID))
            return {false, "Recipient ID does not match the registered parcel recipient ("+p->recipientID+")."};
        if (!trimStr(recipientName).empty() && toUpperStr(trimStr(recipientName)) != toUpperStr(p->recipientName))
            return {false, "Recipient name does not match the registered parcel recipient."};
        if (!isValidServiceType(serviceType)) return {false, "Invalid service type selection."};
        if (!isValidUrgencyType(urgencyType)) return {false, "Invalid urgency selection."};
        if (!isValidStaffID(staffID)) return {false, "Invalid Staff ID. Enter ST01 to ST30."};
        if (nextReqNumber > 9999) return {false, "Four-digit Request ID range exhausted (REQ9999)."};

        ostringstream id; id << "REQ" << setw(4) << setfill('0') << nextReqNumber;
        while (findRequestById(id.str()) != NULL && nextReqNumber <= 9999) {
            ++nextReqNumber; id.str(""); id.clear(); id << "REQ" << setw(4) << setfill('0') << nextReqNumber;
        }
        if (nextReqNumber > 9999) return {false, "Four-digit Request ID range exhausted."};
        ++nextReqNumber;

        ServiceRequestRecord r;
        r.requestID=id.str(); r.parcelID=p->parcelID; r.recipientID=p->recipientID; r.recipientName=p->recipientName;
        r.serviceType=serviceType; r.urgencyType=urgencyType; r.requestDateTime=currentLocalTimestamp();
        r.requestStatus="Pending"; r.requestDetails=trimStr(details).empty() ? serviceType+" requested" : trimStr(details);
        r.createdByStaffID=toUpperStr(trimStr(staffID));
        r.arrivalSeq=nextArrivalSeq++; r.priorityScore=calculatePriorityScore(serviceType,urgencyType,p->parcelType,0);
        string prevParcel=p->parcelStatus;
        if (p->parcelStatus == "Received" || p->parcelStatus == "On Hold") p->parcelStatus="Pending";
        insertRequestAtEnd(r); rebuildActiveStructures();
        syncTask2UpdateParcel(p->parcelID,p->parcelStatus,serviceType);
        appendActivity(r,"Service Request Creation",r.createdByStaffID,prevParcel,p->parcelStatus,"","Pending","",
                       serviceType+" request created; urgency: "+urgencyType,true);
        bool saved=saveTask2Data();
        ServiceRequestRecord* created=findRequestById(r.requestID);
        int finalScore = created ? created->priorityScore : r.priorityScore;
        return {true,"Created "+r.requestID+" | Score "+to_string(finalScore)+
            " | Status: Pending | Queue: "+(finalScore>=45 ? "Priority" : "Normal")+
            (saved ? ". Saved to CSV." : ". WARNING: CSV save failed.")};
    }
    // Backward-compatible overload for any existing Task 2 callers.
    Task2Result createServiceRequest(const string& parcelID, const string& recipientID,
        const string& recipientName, const string& serviceType, const string& details,
        const string& staffID) {
        return createServiceRequest(parcelID,recipientID,recipientName,serviceType,"Normal",details,staffID);
    }

    const ServiceRequestRecord* nextPendingRequest() {
        rebuildActiveStructures();
        if (pendingPQ.peekNext()) return pendingPQ.peekNext();
        return normalActiveQueue.peekFront();
    }

    Task2Result startProcessingRequest(const string& requestIDIn, const string& staffID="") {
        if (!isValidStaffID(staffID)) return {false,"Invalid Staff ID. Enter ST01 to ST30."};
        rebuildActiveStructures();
        string id=trimStr(requestIDIn);
        ServiceRequestRecord selected;
        if (id.empty()) {
            if (!pendingPQ.dequeue(selected) && !normalActiveQueue.deleteQueue(selected))
                return {false,"There are no Pending requests to process."};
        } else {
            ServiceRequestRecord* master=findRequestById(id);
            if (!master) return {false,"Invalid Request ID."};
            if (master->requestStatus != "Pending") return {false,"Only Pending requests can be processed. Current status: "+master->requestStatus};
            if (!pendingPQ.removeById(master->requestID,selected) && !normalActiveQueue.removeById(master->requestID,selected))
                return {false,"Request is not present in either Pending queue. Rebuild and try again."};
        }
        ServiceRequestRecord* master=findRequestById(selected.requestID);
        if (!master) { rebuildActiveStructures(); return {false,"Master request record could not be found."}; }
        ParcelNodeType* p=findParcelById(master->parcelID);
        string prevParcel=p ? p->parcelStatus : "Pending";
        string nextParcel=parcelStatusForProcessing(master->serviceType);
        string resourceNote;
        string resource=syncTask2AssignResource(master->parcelID,master->requestID,master->serviceType,resourceNote);
#ifdef INTEGRATED_SYSTEM_BUILD
        if (resource.empty()) {
            rebuildActiveStructures();
            return {false,"Request remains Pending because no suitable resource was assigned. "+resourceNote};
        }
#endif
        master->requestStatus="Processing"; master->assignedResourceID=resource;
        master->priorityScore=selected.priorityScore; master->carryOver=selected.carryOver;
        if (p) p->parcelStatus=nextParcel;
        syncTask2UpdateParcel(master->parcelID,nextParcel,master->serviceType);
        appendActivity(*master,resource.empty()?"Status Change":"Resource Assignment",staffID,
            prevParcel,nextParcel,"Pending","Processing",resource,
            "Request moved from Pending to Processing"+(resource.empty()?string(""):"; resource "+resource),true);
        rebuildActiveStructures();
        bool saved=saveTask2Data();
        return {true,"Started "+master->requestID+" (Pending -> Processing)"+
            (resource.empty()?"":" | Resource: "+resource)+(saved?". Saved to CSV.":". WARNING: CSV save failed.")};
    }

    Task2Result completeServiceRequest(const string& requestID, const string& verifyRecipientID,
                                       const string& note, const string& staffID="") {
        if (!isValidStaffID(staffID)) return {false,"Invalid Staff ID. Enter ST01 to ST30."};
        ServiceRequestRecord* r=findRequestById(requestID);
        if (!r) return {false,"Invalid Request ID."};
        if (r->requestStatus != "Processing") return {false,"Only Processing requests can be completed."};
        if (r->serviceType == "Recipient Collection" && !sameRecipientID(verifyRecipientID,r->recipientID))
            return {false,"Recipient verification failed. Expected Recipient ID: "+r->recipientID};
        ParcelNodeType* p=findParcelById(r->parcelID);
        string prevParcel=p?p->parcelStatus:"Processing";
        string nextParcel=parcelStatusForCompletion(r->serviceType);
        string resource=r->assignedResourceID, releaseNote;
        syncTask2ReleaseResource(r->parcelID,r->requestID,resource,releaseNote);
        r->requestStatus="Completed"; r->assignedResourceID="";
        if (!trimStr(note).empty()) r->requestDetails += " | Completion note: "+trimStr(note);
        if (p) p->parcelStatus=nextParcel;
        syncTask2UpdateParcel(r->parcelID,nextParcel,r->serviceType);
        appendActivity(*r,nextParcel=="Collected"?"Collection Confirmation":"Status Change",staffID,prevParcel,nextParcel,"Processing","Completed",resource,
            trimStr(note).empty()?"Service request completed":trimStr(note),false);
        rebuildActiveStructures(); bool saved=saveTask2Data();
        return {true,"Completed "+r->requestID+" (Processing -> Completed)"+
            (saved?". Saved to CSV.":". WARNING: CSV save failed.")};
    }

    Task2Result returnServiceRequest(const string& requestID, const string& reason,
                                     const string& staffID="") {
        if (!isValidStaffID(staffID)) return {false,"Invalid Staff ID. Enter ST01 to ST30."};
        ServiceRequestRecord* r=findRequestById(requestID);
        if (!r) return {false,"Invalid Request ID."};
        if (r->requestStatus != "Processing") return {false,"Only Processing requests can be returned."};
        if (trimStr(reason).empty()) return {false,"Return reason is required."};
        ParcelNodeType* p=findParcelById(r->parcelID);
        string prevParcel=p?p->parcelStatus:"Processing";
        string resource=r->assignedResourceID, releaseNote;
        syncTask2ReleaseResource(r->parcelID,r->requestID,resource,releaseNote);
        r->requestStatus="Returned"; r->returnReason=trimStr(reason); r->assignedResourceID="";
        if (p) p->parcelStatus="Returned";
        syncTask2UpdateParcel(r->parcelID,"Returned",r->serviceType);
        appendActivity(*r,"Return Processing",staffID,prevParcel,"Returned","Processing","Returned",resource,
            "Return reason: "+r->returnReason,false);
        rebuildActiveStructures(); bool saved=saveTask2Data();
        return {true,"Returned "+r->requestID+". Reason saved separately."+
            (saved?" Saved to CSV.":" WARNING: CSV save failed.")};
    }

    Task2Result cancelServiceRequest(const string& requestID, const string& reason,
                                     const string& staffID="") {
        if (!isValidStaffID(staffID)) return {false,"Invalid Staff ID. Enter ST01 to ST30."};
        ServiceRequestRecord* r=findRequestById(requestID);
        if (!r) return {false,"Invalid Request ID."};
        if (r->requestStatus != "Pending" && r->requestStatus != "Processing")
            return {false,"Only Pending or Processing requests can be cancelled."};
        if (trimStr(reason).empty()) return {false,"Cancellation reason is required."};
        string prevReq=r->requestStatus, resource=r->assignedResourceID, releaseNote;
        ParcelNodeType* p=findParcelById(r->parcelID);
        string prevParcel=p?p->parcelStatus:"Pending";
        if (prevReq == "Processing") syncTask2ReleaseResource(r->parcelID,r->requestID,resource,releaseNote);
        r->requestStatus="Cancelled"; r->cancelReason=trimStr(reason); r->assignedResourceID="";
        if (p) p->parcelStatus="Cancelled";
        syncTask2UpdateParcel(r->parcelID,"Cancelled",r->serviceType);
        appendActivity(*r,"Cancellation",staffID,prevParcel,"Cancelled",prevReq,"Cancelled",resource,
            "Cancellation reason: "+r->cancelReason,false);
        rebuildActiveStructures(); bool saved=saveTask2Data();
        return {true,"Cancelled "+r->requestID+" ("+prevReq+" -> Cancelled). Reason saved separately."+
            (saved?" Saved to CSV.":" WARNING: CSV save failed.")};
    }

    // Compatibility wrapper for previous menu/API callers.
    Task2Result finalizeProcessingRequest(const string& id, const string& verifyRecipientID,
                                          const string& note, const string& staffID="") {
        ServiceRequestRecord* r=findRequestById(id);
        if (r && r->serviceType == "Return to Sender") return returnServiceRequest(id,note,staffID);
        return completeServiceRequest(id,verifyRecipientID,note,staffID);
    }

    void displayOverallActiveRequests() {
        rebuildActiveStructures();
        cout << "\n============================================= ACTIVE SERVICE REQUESTS =============================================\n";
        cout << left << setw(10) << "Request" << setw(9) << "Parcel" << setw(21) << "Recipient"
             << setw(22) << "Service" << setw(7) << "Score" << setw(13) << "Status"
             << setw(18) << "Request Time" << "Queue\n" << string(115,'-') << "\n";
        int shown=0;
        // Display in operational order: Priority Queue, Normal FIFO, then Processing.
        for (PriorityNode* q=pendingPQ.queueFront; q; q=q->next) {
            const ServiceRequestRecord& r=q->info;
            cout << left << setw(10) << r.requestID << setw(9) << r.parcelID << setw(21) << fitCol(r.recipientName,19)
                 << setw(22) << fitCol(r.serviceType,20) << setw(7) << r.priorityScore << setw(13) << "Pending"
                 << setw(18) << r.requestDateTime << (r.carryOver?"Carry-over":"Priority") << "\n";
            ++shown;
        }
        for (QueueNodeType* q=normalActiveQueue.queueFront; q; q=q->link) {
            const ServiceRequestRecord& r=q->info;
            cout << left << setw(10) << r.requestID << setw(9) << r.parcelID << setw(21) << fitCol(r.recipientName,19)
                 << setw(22) << fitCol(r.serviceType,20) << setw(7) << r.priorityScore << setw(13) << "Pending"
                 << setw(18) << r.requestDateTime << "Normal" << "\n";
            ++shown;
        }
        for (RequestNodeType* n=head; n; n=n->link) if (n->info.requestStatus=="Processing") {
            const ServiceRequestRecord& r=n->info;
            cout << left << setw(10) << r.requestID << setw(9) << r.parcelID << setw(21) << fitCol(r.recipientName,19)
                 << setw(22) << fitCol(r.serviceType,20) << setw(7) << r.priorityScore << setw(13) << "Processing"
                 << setw(18) << r.requestDateTime << "In Progress" << "\n";
            ++shown;
        }
        if (!shown) cout << "  No active requests.\n";
        const ServiceRequestRecord* next= pendingPQ.peekNext() ? pendingPQ.peekNext() : normalActiveQueue.peekFront();
        cout << "\nNext Pending Request: " << (next?next->requestID:"None") << "\n";
        cout << "Active requests displayed: " << shown << "\n";
    }
    void displayActiveRequests(bool reverseOrder=false) {
        rebuildActiveStructures(); pendingPQ.displayQueue(reverseOrder); normalActiveQueue.displayQueue();
        displayProcessingRequests();
    }
    void displayProcessingRequests() const {
        cout << "\n=== PROCESSING REQUESTS (MASTER LINKED LIST) ===\n";
        int pos=1;
        for (RequestNodeType* n=head; n; n=n->link) if (n->info.requestStatus=="Processing") {
            const ServiceRequestRecord& r=n->info;
            cout << pos++ << ". " << r.requestID << " | Parcel " << r.parcelID << " | "
                 << r.serviceType << " | Resource: " << (r.assignedResourceID.empty()?"Not recorded":r.assignedResourceID) << "\n";
        }
        if (pos==1) cout << "  No Processing requests.\n";
    }
    void displayNormalActiveQueue() { rebuildActiveStructures(); normalActiveQueue.displayQueue(); }
    void displayPriorityQueue(bool reverse=false) { rebuildActiveStructures(); pendingPQ.displayQueue(reverse); }
    void displayNextRequestDecision() {
        rebuildActiveStructures();
        if (!pendingPQ.isEmpty()) pendingPQ.displayNextDecision();
        else if (!normalActiveQueue.isEmpty()) {
            const ServiceRequestRecord* r=normalActiveQueue.peekFront();
            cout << "\n=== NEXT REQUEST TO BE HANDLED ===\n  " << r->requestID
                 << " is first in the Normal Active FIFO Queue (Score " << r->priorityScore << ").\n";
        } else cout << "\nNo Pending requests are available.\n";
    }
    void displayRequestHistory() const {
        cout << "\n=============================================== ALL REQUEST HISTORY ===============================================\n";
        cout << left << setw(10) << "Request" << setw(9) << "Parcel" << setw(21) << "Recipient"
             << setw(22) << "Service" << setw(13) << "Status" << setw(18) << "Request Time" << "Reason / Details\n";
        cout << string(115,'-') << "\n";
        int countShown=0;
        for (RequestNodeType* n=head; n; n=n->link) {
            const ServiceRequestRecord& r=n->info;
            string extra = r.requestStatus=="Returned" ? r.returnReason :
                           (r.requestStatus=="Cancelled" ? r.cancelReason : r.requestDetails);
            cout << left << setw(10) << r.requestID << setw(9) << r.parcelID << setw(21) << fitCol(r.recipientName,19)
                 << setw(22) << fitCol(r.serviceType,20) << setw(13) << r.requestStatus
                 << setw(18) << r.requestDateTime << fitCol(extra,32) << "\n";
            ++countShown;
        }
        if (!countShown) cout << "  No service request history.\n";
        cout << "Total records: " << countShown << "\n";
    }
    void displayArchivedRequests() const {
        cout << "\n=== COMPLETED, CANCELLED & RETURNED REQUESTS ===\n";
        int shown=0; printHistoricalRecursive(head,shown);
        if (!shown) cout << "  No archived requests.\n";
        cout << "Total archived requests: " << shown << "\n";
    }
    int displaySearchResults(const string& searchType, const string& query) const {
        int found=0; string target=toUpperStr(trimStr(query));
        for (RequestNodeType* n=head; n; n=n->link) {
            const ServiceRequestRecord& r=n->info; bool match=false;
            if (searchType=="request") match=toUpperStr(r.requestID)==target;
            else if (searchType=="parcel") match=sameParcelID(r.parcelID,query);
            else if (searchType=="recipient") match=sameRecipientID(r.recipientID,query);
            if (!match) continue;
            cout << "\nRequest ID: " << r.requestID << " | Parcel: " << r.parcelID
                 << " | Recipient: " << r.recipientID << " (" << r.recipientName << ")\n"
                 << "Service: " << r.serviceType << " | Urgency: " << r.urgencyType << "\n"
                 << "Request Date/Time: " << r.requestDateTime << "\n"
                 << "Details: " << r.requestDetails << "\n";
            if (!r.returnReason.empty()) cout << "Return Reason: " << r.returnReason << "\n";
            if (!r.cancelReason.empty()) cout << "Cancel Reason: " << r.cancelReason << "\n";
            if (!r.assignedResourceID.empty()) cout << "Assigned Resource: " << r.assignedResourceID << "\n";
            ++found;
        }
        if (!found) cout << "[NOT FOUND] No matching service request.\n";
        else cout << "Matching records: " << found << "\n";
        return found;
    }
    void displayRequestDetails(const ServiceRequestRecord& r) const {
        cout << "\n---------------- SERVICE REQUEST DETAILS ----------------\n"
             << "Request ID       : " << r.requestID << "\n"
             << "Parcel ID        : " << r.parcelID << "\n"
             << "Recipient ID     : " << r.recipientID << "\n"
             << "Recipient Name   : " << r.recipientName << "\n"
             << "Service Type     : " << r.serviceType << "\n"
             << "Urgency          : " << r.urgencyType << "\n"
             << "Request DateTime : " << r.requestDateTime << "\n"
             << "Priority Score   : " << r.priorityScore << "\n"
             << "Current Status   : " << r.requestStatus << "\n"
             << "Details          : " << r.requestDetails << "\n";
        if (!r.returnReason.empty()) cout << "Return Reason    : " << r.returnReason << "\n";
        if (!r.cancelReason.empty()) cout << "Cancel Reason    : " << r.cancelReason << "\n";
        cout << "---------------------------------------------------------\n";
    }

    static void runExceptionVerificationSuite() {
        cout << "\n=== TASK 2 EXCEPTION / PRIORITY VERIFICATION ===\n";
        ServicePriorityQueue emptyPriority;
        ServiceExecutionQueue emptyNormal;
        ServiceRequestRecord out;
        cout << "1. Empty Priority Queue dequeue : " << (!emptyPriority.dequeue(out) ? "PASS" : "FAIL") << "\n";
        cout << "2. Empty Normal Queue dequeue   : " << (!emptyNormal.deleteQueue(out) ? "PASS" : "FAIL") << "\n";

        ServiceRequestRecord carry, fresh;
        carry.requestID="REQ0001"; carry.carryOver=true; carry.priorityScore=50;
        carry.requestDateTime="2026-11-07 09:00"; carry.arrivalSeq=1;
        fresh.requestID="REQ0002"; fresh.carryOver=false; fresh.priorityScore=100;
        fresh.requestDateTime="2026-11-08 06:10"; fresh.arrivalSeq=2;
        cout << "3. Carry-over precedes new request : " << (hasHigherPriority(carry,fresh) ? "PASS" : "FAIL") << "\n";

        ServiceRequestRecord earlier=carry, later=carry;
        earlier.carryOver=false; later.carryOver=false;
        earlier.priorityScore=later.priorityScore=60;
        later.requestDateTime="2026-11-07 22:00"; later.arrivalSeq=2;
        cout << "4. Earlier timestamp wins equal score : " << (hasHigherPriority(earlier,later) ? "PASS" : "FAIL") << "\n";
        cout << "5. Separate urgency + parcel bonuses : "
             << (calculatePriorityScore("Recipient Collection","Emergency","Fragile Parcel",0)==70 ? "PASS" : "FAIL") << "\n";
        cout << "6. Valid staff IDs ST01 and ST30 : "
             << (isValidStaffID("ST01") && isValidStaffID("ST30") ? "PASS" : "FAIL") << "\n";
        cout << "7. Reject invalid staff IDs ST00/ST31/STF001/ST1 : "
             << (!isValidStaffID("ST00") && !isValidStaffID("ST31") &&
                 !isValidStaffID("STF001") && !isValidStaffID("ST1") ? "PASS" : "FAIL") << "\n";
        cout << "8. Parcel ID format P followed by four digits : "
             << (isValidParcelIDFormat("P1021") && !isValidParcelIDFormat("P1ABC") &&
                 !isValidParcelIDFormat("P123XYZ") ? "PASS" : "FAIL") << "\n";
        cout << "9. Full identifier comparison prevents numeric-only matches : "
             << (!sameParcelID("P1001","X1001") && !sameRecipientID("REC001","XYZ001") ? "PASS" : "FAIL") << "\n";
        cout << "10. Completion status follows Task 1 hand-over vocabulary : "
             << (parcelStatusForCompletion("Recipient Collection")=="Collected" &&
                 parcelStatusForCompletion("Campus Delivery")=="Collected" &&
                 parcelStatusForCompletion("Special Handling")=="Ready for Collection" &&
                 parcelStatusForCompletion("Re-delivery")=="Collected" ? "PASS" : "FAIL") << "\n";
        cout << "11. Four-digit Request ID formatting : REQ" << setw(4) << setfill('0') << 2020 << setfill(' ') << "\n";
    }
};

} // namespace task2
#endif
