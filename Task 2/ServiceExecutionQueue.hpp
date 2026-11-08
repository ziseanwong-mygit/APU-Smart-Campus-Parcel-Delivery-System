// =============================================================================
// FILE: Task 2/ServiceExecutionQueue.hpp
// MODULE: Task 2 - Normal FIFO Queue & Service Request Execution Manager
// AUTHOR: Lim Shu Ye (TP077096)
// SYLLABUS: Chapter 10 Slide 15 ("Queues using Linked Nodes": queueFront, queueRear, count)
//           & Chapter 8 Singly Linked List (head, tail, size, recursive reverse print)
// =============================================================================
#ifndef SERVICE_EXECUTION_QUEUE_HPP
#define SERVICE_EXECUTION_QUEUE_HPP

#include <fstream>
#include <sstream>
#include "ServicePriorityQueue.hpp"

namespace task2 {

// Cross-module sync hooks (implemented in main.cpp when integrated)
string syncTask2AssignResource(const string& parcelID, const string& requestID, const string& serviceType, string& outNote);
bool syncTask2ReleaseResource(const string& parcelID, const string& requestID, string& outReleasedResID, string& outNote);
void syncTask2UpdateParcel(const string& parcelID, const string& newParcelStatus, const string& serviceType);
void syncTask2RecordActivity(const string& parcelID, const string& requestID, const string& resourceID,
                             const string& activityType, const string& staffID,
                             const string& prevParcelStatus, const string& newParcelStatus,
                             const string& prevReqStatus, const string& newReqStatus,
                             const string& prevResStatus, const string& newResStatus,
                             const string& description, bool reversible);

#ifndef INTEGRATED_SYSTEM_BUILD
inline string syncTask2AssignResource(const string&, const string&, const string&, string& n) { n = ""; return ""; }
inline bool syncTask2ReleaseResource(const string&, const string&, string&, string&) { return false; }
inline void syncTask2UpdateParcel(const string&, const string&, const string&) {}
inline void syncTask2RecordActivity(const string&, const string&, const string&, const string&, const string&,
                                    const string&, const string&, const string&, const string&, const string&,
                                    const string&, const string&, bool) {}
#endif

// CSV helpers
inline string csvEscape(const string& v) {
    if (v.find(',') == string::npos && v.find('"') == string::npos) return v;
    string out = "\"";
    for (size_t i = 0; i < v.size(); ++i) out += (v[i] == '"') ? "\"\"" : string(1, v[i]);
    return out + "\"";
}

inline void parseCSV(const string& line, string f[], int maxF, int& count) {
    count = 0;
    string cur;
    bool inQ = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '"') inQ = !inQ;
        else if (c == ',' && !inQ) { if (count < maxF) f[count++] = trimStr(cur); cur = ""; }
        else if (c != '\r') cur += c;
    }
    if (count < maxF) f[count++] = trimStr(cur);
}

// =============================================================================
// COMPULSORY DATA STRUCTURE 2: NORMAL FIFO QUEUE (SINGLY LINKED NODES)
// Reference: Chapter 10 Slide 15 ("Queues using Linked Nodes")
// =============================================================================
struct QueueNodeType {
    ServiceRequestRecord info;
    QueueNodeType* link;
};

class ServiceExecutionQueue {
public:
    QueueNodeType* queueFront; // Queue's first node (head)
    QueueNodeType* queueRear;  // Queue's last node (tail)
    int count;

    ServiceExecutionQueue() : queueFront(NULL), queueRear(NULL), count(0) {}
    ~ServiceExecutionQueue() { clear(); }

    bool isEmpty() const { return count == 0; }
    int size() const { return count; }

    void clear() {
        QueueNodeType* current = queueFront;
        while (queueFront != NULL) {
            current = queueFront->link;
            delete queueFront;
            queueFront = current;
        }
        queueRear = NULL;
        count = 0;
    }

    // Add new node to queueRear: O(1) (Chapter 10 Slide 15)
    void addQueue(const ServiceRequestRecord& elem) {
        QueueNodeType* newNode = new QueueNodeType;
        newNode->info = elem;
        newNode->link = NULL;
        if (queueFront == NULL) queueFront = queueRear = newNode;
        else {
            queueRear->link = newNode;
            queueRear = newNode;
        }
        count++;
    }

    // Remove first node from queueFront: O(1) (Chapter 10 Slide 15)
    bool deleteQueue(ServiceRequestRecord& out) {
        if (queueFront == NULL) return false;
        QueueNodeType* toBeDeleted = queueFront;
        out = toBeDeleted->info;
        queueFront = queueFront->link;
        if (queueFront == NULL) queueRear = NULL;
        delete toBeDeleted;
        count--;
        return true;
    }

    const ServiceRequestRecord* peekFront() const {
        return queueFront != NULL ? &queueFront->info : NULL;
    }

    // Remove specific Processing request when completed, returned, or cancelled: O(n)
    bool removeById(const string& reqID, ServiceRequestRecord& out) {
        QueueNodeType* prev = NULL;
        QueueNodeType* cur = queueFront;
        while (cur != NULL) {
            if (cur->info.requestID == reqID) {
                out = cur->info;
                if (prev == NULL) queueFront = cur->link;
                else prev->link = cur->link;
                if (cur == queueRear) queueRear = prev;
                delete cur;
                count--;
                return true;
            }
            prev = cur;
            cur = cur->link;
        }
        return false;
    }

    // Display Normal Processing FIFO Queue
    void displayQueue() const {
        cout << "\n=== PART B: PROCESSING EXECUTION QUEUE (NORMAL LINKED FIFO QUEUE) ===\n";
        if (isEmpty()) {
            cout << "  [Empty] No Processing requests in FIFO Queue.\n";
            return;
        }
        cout << left << setw(6) << "FIFO" << setw(10) << "Req ID" << setw(9) << "Parcel"
             << setw(22) << "Recipient" << setw(22) << "Service Type" << setw(18) << "Request Time"
             << "Resource / Details\n" << string(118, '-') << "\n";
        int pos = 1;
        for (QueueNodeType* cur = queueFront; cur != NULL; cur = cur->link) {
            const ServiceRequestRecord& r = cur->info;
            cout << left << setw(6) << pos++ << setw(10) << r.requestID << setw(9) << r.parcelID
                 << setw(22) << fitCol(r.recipientID + " " + r.recipientName, 20)
                 << setw(22) << r.serviceType << setw(18) << r.requestDateTime
                 << (r.assignedResourceID.empty() ? "" : "[" + r.assignedResourceID + "] ")
                 << fitCol(r.requestDetails, 26) << "\n";
        }
    }
};

// =============================================================================
// SERVICE REQUEST MANAGER (COORDINATES PRIORITY QUEUE + NORMAL FIFO QUEUE)
// =============================================================================
class ServiceRequestManager {
private:
    ServicePriorityQueue pendingPQ;        // Priority Queue for "Pending" requests
    ServiceExecutionQueue processingQueue; // Normal FIFO Queue for "Processing" requests
    RequestNodeType* head;                 // Master Singly Linked List head (Chapter 8 Slide 5)
    RequestNodeType* tail;                 // Master Singly Linked List tail
    int size;
    ParcelNodeType* parcelHead;            // Parcel Singly Linked List head
    ParcelNodeType* parcelTail;
    int parcelSize;
    int nextReqNumber;
    int nextArrivalSeq;
    string activeParcelCsvPath;
    string activeRequestCsvPath;

    void printArchivedRecursive(RequestNodeType* cur, int& shown) const {
        if (cur == NULL) return;
        printArchivedRecursive(cur->link, shown); // Chapter 8 Slide 12 Recursive Reverse Print
        const ServiceRequestRecord& r = cur->info;
        if (r.requestStatus == "Completed" || r.requestStatus == "Cancelled" || r.requestStatus == "Returned") {
            cout << "| " << left << setw(8) << r.requestID << " | " << setw(7) << r.parcelID << " | "
                 << setw(20) << fitCol(r.recipientID + " " + r.recipientName, 20) << " | "
                 << setw(21) << r.serviceType << " | " << setw(11) << r.requestStatus << " | "
                 << setw(17) << r.requestDateTime << " | " << setw(30) << fitCol(r.requestDetails, 30) << " |\n";
            shown++;
        }
    }

public:
    ServiceRequestManager()
        : head(NULL), tail(NULL), size(0), parcelHead(NULL), parcelTail(NULL),
          parcelSize(0), nextReqNumber(2020), nextArrivalSeq(1),
          activeParcelCsvPath("Parcels.csv"), activeRequestCsvPath("ServiceRequests.csv") {}

    ~ServiceRequestManager() { clearAll(); }

    void clearAll() {
        while (head != NULL) { RequestNodeType* t = head->link; delete head; head = t; }
        while (parcelHead != NULL) { ParcelNodeType* t = parcelHead->link; delete parcelHead; parcelHead = t; }
        tail = NULL; parcelTail = NULL; size = 0; parcelSize = 0;
        pendingPQ.clear(); processingQueue.clear();
    }

    const ServicePriorityQueue& getPendingPriorityQueue() const { return pendingPQ; }
    const ServiceExecutionQueue& getProcessingFIFOQueue() const { return processingQueue; }
    RequestNodeType* getMasterHead() const { return head; }
    ParcelNodeType* getParcelHead() const { return parcelHead; }
    int getMasterSize() const { return size; }
    int getParcelSize() const { return parcelSize; }

    void insertRequestAtEnd(const ServiceRequestRecord& r) {
        RequestNodeType* n = new RequestNodeType{r, NULL};
        if (head == NULL) head = tail = n;
        else { tail->link = n; tail = n; }
        size++;
    }

    void insertParcelAtEnd(const ParcelNodeType& p) {
        ParcelNodeType* n = new ParcelNodeType(p);
        n->link = NULL;
        if (parcelHead == NULL) parcelHead = parcelTail = n;
        else { parcelTail->link = n; parcelTail = n; }
        parcelSize++;
    }

    ParcelNodeType* findParcelById(const string& pid) const {
        for (ParcelNodeType* cur = parcelHead; cur != NULL; cur = cur->link)
            if (sameParcelID(cur->parcelID, pid)) return cur;
        return NULL;
    }

    ServiceRequestRecord* findRequestById(const string& rid) const {
        string target = toUpperStr(trimStr(rid));
        for (RequestNodeType* cur = head; cur != NULL; cur = cur->link)
            if (toUpperStr(cur->info.requestID) == target) return &cur->info;
        return NULL;
    }

    ServiceRequestRecord* findActiveRequestByParcel(const string& pid) const {
        for (RequestNodeType* cur = head; cur != NULL; cur = cur->link)
            if (sameParcelID(cur->info.parcelID, pid) &&
                (cur->info.requestStatus == "Pending" || cur->info.requestStatus == "Processing"))
                return &cur->info;
        return NULL;
    }

    void rebuildActiveStructures() {
        pendingPQ.clear();
        processingQueue.clear();
        for (RequestNodeType* cur = head; cur != NULL; cur = cur->link) {
            ParcelNodeType* p = findParcelById(cur->info.parcelID);
            cur->info.priorityScore = calculatePriorityScore(
                cur->info.serviceType, p ? p->parcelType : "Standard Parcel", cur->info.requestDetails);
            if (cur->info.requestStatus == "Pending") pendingPQ.enqueue(cur->info);
            else if (cur->info.requestStatus == "Processing") processingQueue.addQueue(cur->info);
        }
    }

    bool loadFromCSV(const string& pPath = "Parcels.csv", const string& rPath = "ServiceRequests.csv") {
        clearAll();
        nextArrivalSeq = 1;
        activeParcelCsvPath = pPath;
        activeRequestCsvPath = rPath;

        ifstream pf(activeParcelCsvPath.c_str());
        if (!pf.is_open()) {
            activeParcelCsvPath = "../" + pPath;
            pf.open(activeParcelCsvPath.c_str());
            if (!pf.is_open()) return false;
        }
        string line, f[16]; int n = 0;
        getline(pf, line);
        while (getline(pf, line)) {
            if (trimStr(line).empty()) continue;
            parseCSV(line, f, 16, n);
            if (n >= 10) insertParcelAtEnd({f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], f[8], f[9], NULL});
        }
        pf.close();

        ifstream rf(activeRequestCsvPath.c_str());
        if (!rf.is_open()) {
            activeRequestCsvPath = "../" + rPath;
            rf.open(activeRequestCsvPath.c_str());
            if (!rf.is_open()) return false;
        }
        getline(rf, line);
        while (getline(rf, line)) {
            if (trimStr(line).empty()) continue;
            parseCSV(line, f, 16, n);
            if (n < 9) continue;
            ServiceRequestRecord r;
            r.requestID = f[0]; r.parcelID = f[1]; r.recipientID = f[2]; r.recipientName = f[3];
            r.serviceType = f[4]; r.requestDateTime = f[5]; r.requestStatus = f[6];
            r.requestDetails = f[7]; r.createdByStaffID = f[8]; r.arrivalSeq = nextArrivalSeq++;
            if (r.requestID.size() > 3) {
                int num = atoi(r.requestID.substr(3).c_str());
                if (num >= nextReqNumber) nextReqNumber = num + 1;
            }
            insertRequestAtEnd(r);
        }
        rf.close();
        rebuildActiveStructures();
        return true;
    }

    void saveToCSV(const string& pPath = "", const string& rPath = "") const {
        string rTarget = rPath.empty() ? activeRequestCsvPath : rPath;
        string pTarget = pPath.empty() ? activeParcelCsvPath : pPath;
        ofstream ro(rTarget.c_str());
        if (ro.is_open()) {
            ro << "RequestID,ParcelID,RecipientID,RecipientName,ServiceType,RequestDateTime,RequestStatus,RequestDetails,CreatedByStaffID\n";
            for (RequestNodeType* c = head; c != NULL; c = c->link) {
                const ServiceRequestRecord& r = c->info;
                ro << r.requestID << "," << r.parcelID << "," << r.recipientID << ","
                   << csvEscape(r.recipientName) << "," << r.serviceType << "," << r.requestDateTime << ","
                   << r.requestStatus << "," << csvEscape(r.requestDetails) << "," << r.createdByStaffID << "\n";
            }
        }
        ofstream po(pTarget.c_str());
        if (po.is_open()) {
            po << "ParcelID,RecipientID,RecipientName,CompanyID,DeliveryCompany,ParcelType,CategoryID,ArrivalDateTime,ParcelStatus,HandlingNotes\n";
            for (ParcelNodeType* p = parcelHead; p != NULL; p = p->link) {
                po << p->parcelID << "," << p->recipientID << "," << csvEscape(p->recipientName) << ","
                   << p->companyID << "," << csvEscape(p->deliveryCompany) << "," << p->parcelType << ","
                   << p->categoryID << "," << p->arrivalDateTime << "," << p->parcelStatus << ","
                   << csvEscape(p->handlingNotes) << "\n";
            }
        }
    }

    // 1. Create a Service Request (Inserts into Priority Queue)
    Task2Result createServiceRequest(const string& parcelIDIn, const string& recIDIn,
                                     const string& recNameIn, const string& serviceType,
                                     const string& details, const string& staffID) {
        if (!isValidParcelIDFormat(parcelIDIn))
            return {false, "Invalid Parcel ID format '" + parcelIDIn + "'. Expected P + 4-6 digits, e.g. P1001."};
        ParcelNodeType* p = findParcelById(parcelIDIn);
        if (p == NULL)
            return {false, "Invalid Parcel ID: Parcel '" + parcelIDIn + "' does not exist."};
        if (p->parcelStatus == "Collected" || p->parcelStatus == "Returned" ||
            p->parcelStatus == "Cancelled" || p->parcelStatus == "Missing")
            return {false, "Invalid operation: Parcel '" + p->parcelID + "' is already '" + p->parcelStatus + "'."};
        if (findActiveRequestByParcel(p->parcelID) != NULL)
            return {false, "Duplicate request blocked: Parcel '" + p->parcelID + "' already has an active request."};
        if (!trimStr(recIDIn).empty() && !sameRecipientID(recIDIn, p->recipientID))
            return {false, "Incorrect recipient ID '" + recIDIn + "' (expected " + p->recipientID + ")."};
        if (!trimStr(recNameIn).empty() && toUpperStr(trimStr(recNameIn)) != toUpperStr(p->recipientName))
            return {false, "Incorrect recipient name '" + recNameIn + "' (expected " + p->recipientName + ")."};

        ostringstream idOss; idOss << "REQ" << nextReqNumber++;
        ServiceRequestRecord rec;
        rec.requestID = idOss.str();
        rec.parcelID = p->parcelID;
        rec.recipientID = p->recipientID;
        rec.recipientName = p->recipientName;
        rec.serviceType = serviceType;
        rec.requestDateTime = currentLocalTimestamp();
        rec.requestStatus = "Pending";
        rec.requestDetails = trimStr(details).empty() ? (serviceType + " requested") : trimStr(details);
        rec.createdByStaffID = trimStr(staffID).empty() ? "STF001" : toUpperStr(trimStr(staffID));
        rec.arrivalSeq = nextArrivalSeq++;
        rec.priorityScore = calculatePriorityScore(rec.serviceType, p->parcelType, rec.requestDetails);

        string prevStatus = p->parcelStatus;
        if (p->parcelStatus == "Received" || p->parcelStatus == "On Hold") p->parcelStatus = "Pending";

        insertRequestAtEnd(rec);
        pendingPQ.enqueue(rec);
        syncTask2UpdateParcel(p->parcelID, p->parcelStatus, rec.serviceType);
        syncTask2RecordActivity(p->parcelID, rec.requestID, "", "Service Request Creation",
                                rec.createdByStaffID, prevStatus, p->parcelStatus, "", "Pending",
                                "", "", rec.serviceType + " request created", true);
        saveToCSV();
        return {true, "Created " + rec.requestID + " for Parcel " + rec.parcelID +
                      " (" + rec.serviceType + ", Score " + to_string(rec.priorityScore) + ", Status: Pending)."};
    }

    // 2. Dispatch Request from Priority Queue -> Normal Processing FIFO Queue
    Task2Result startProcessingRequest(const string& reqIDIn, const string& staffID = "STF001") {
        if (pendingPQ.isEmpty())
            return {false, "Empty Pending Priority Queue: No Pending requests awaiting dispatch."};

        ServiceRequestRecord sel;
        string tieNote = "";
        if (trimStr(reqIDIn).empty()) {
            if (pendingPQ.queueFront->next != NULL &&
                pendingPQ.queueFront->next->info.priorityScore == pendingPQ.queueFront->info.priorityScore) {
                tieNote = " [FCFS Tie-Break over " + pendingPQ.queueFront->next->info.requestID + "]";
            }
            pendingPQ.dequeue(sel);
        } else {
            ServiceRequestRecord* f = findRequestById(reqIDIn);
            if (f == NULL) return {false, "Invalid Request ID '" + reqIDIn + "'."};
            if (f->requestStatus != "Pending")
                return {false, "Cannot dispatch: Request '" + f->requestID + "' is already '" + f->requestStatus + "'."};
            pendingPQ.removeById(f->requestID, sel);
        }

        ParcelNodeType* p = findParcelById(sel.parcelID);
        string prevP = p ? p->parcelStatus : "Pending";
        string nextP = (sel.serviceType == "Recipient Collection") ? "Ready for Collection" :
                       (sel.serviceType == "Campus Delivery" || sel.serviceType == "Re-delivery") ? "Out for Delivery" : "Processing";

        string resNote, assignedRes = syncTask2AssignResource(sel.parcelID, sel.requestID, sel.serviceType, resNote);
        sel.requestStatus = "Processing";
        sel.assignedResourceID = assignedRes;

        ServiceRequestRecord* masterRec = findRequestById(sel.requestID);
        if (masterRec) { masterRec->requestStatus = "Processing"; masterRec->assignedResourceID = assignedRes; }
        if (p) p->parcelStatus = nextP;

        processingQueue.addQueue(sel);
        syncTask2UpdateParcel(sel.parcelID, nextP, sel.serviceType);
        syncTask2RecordActivity(sel.parcelID, sel.requestID, assignedRes,
                                assignedRes.empty() ? "Status Change" : "Resource Assignment",
                                trimStr(staffID).empty() ? "STF001" : toUpperStr(trimStr(staffID)),
                                prevP, nextP, "Pending", "Processing",
                                assignedRes.empty() ? "" : "Available", assignedRes.empty() ? "" : "Occupied",
                                "Dispatched " + sel.requestID + " for processing", true);
        saveToCSV();
        return {true, "Dispatched " + sel.requestID + " (Pending -> Processing)" + tieNote +
                      " | Parcel: " + nextP + (assignedRes.empty() ? "" : " | Resource: " + assignedRes)};
    }

    // 3. Complete or Return Request from Normal Processing FIFO Queue
    Task2Result finalizeProcessingRequest(const string& reqIDIn, const string& verifyRecID,
                                          const string& note, const string& staffID = "STF001") {
        string rid = trimStr(reqIDIn);
        if (rid.empty()) {
            if (processingQueue.isEmpty()) return {false, "Empty Processing FIFO Queue."};
            rid = processingQueue.peekFront()->requestID;
        }
        ServiceRequestRecord* m = findRequestById(rid);
        if (m == NULL) return {false, "Invalid Request ID '" + rid + "'."};
        if (m->requestStatus != "Processing")
            return {false, "Cannot complete: Request '" + m->requestID + "' is '" + m->requestStatus + "'."};
        if (m->serviceType != "Return to Sender" && !trimStr(verifyRecID).empty() &&
            !sameRecipientID(verifyRecID, m->recipientID))
            return {false, "Incorrect collection verification: Recipient ID '" + verifyRecID +
                           "' does not match '" + m->recipientID + "'. Handover refused."};

        ServiceRequestRecord dummy;
        processingQueue.removeById(m->requestID, dummy);

        string finalReq = (m->serviceType == "Return to Sender") ? "Returned" : "Completed";
        string finalPar = (m->serviceType == "Return to Sender") ? "Returned" : "Collected";
        ParcelNodeType* p = findParcelById(m->parcelID);
        string prevP = p ? p->parcelStatus : "Processing";

        m->requestStatus = finalReq;
        if (!trimStr(note).empty()) m->requestDetails += " | " + trimStr(note);
        if (p) p->parcelStatus = finalPar;

        string relRes = m->assignedResourceID, relNote;
        syncTask2ReleaseResource(m->parcelID, m->requestID, relRes, relNote);
        m->assignedResourceID = "";

        syncTask2UpdateParcel(m->parcelID, finalPar, m->serviceType);
        syncTask2RecordActivity(m->parcelID, m->requestID, relRes,
                                finalReq == "Returned" ? "Return" : "Collection Confirmation",
                                trimStr(staffID).empty() ? "STF001" : toUpperStr(trimStr(staffID)),
                                prevP, finalPar, "Processing", finalReq,
                                relRes.empty() ? "" : "Occupied", relRes.empty() ? "" : "Available",
                                trimStr(note).empty() ? "Completed " + m->requestID : trimStr(note), false);
        saveToCSV();
        return {true, "Finalized " + m->requestID + " -> " + finalReq + " | Parcel " + m->parcelID + ": " + finalPar};
    }

    // 4. Cancel an Active Request (from Priority Queue or Normal FIFO Queue)
    Task2Result cancelServiceRequest(const string& reqIDIn, const string& reason, const string& staffID = "STF005") {
        ServiceRequestRecord* m = findRequestById(reqIDIn);
        if (m == NULL) return {false, "Invalid Request ID '" + reqIDIn + "'."};
        if (m->requestStatus == "Completed" || m->requestStatus == "Returned" || m->requestStatus == "Cancelled")
            return {false, "Cannot cancel: Request '" + m->requestID + "' is already '" + m->requestStatus + "'."};

        string prevReq = m->requestStatus, relRes = m->assignedResourceID, relNote;
        ServiceRequestRecord dummy;
        if (prevReq == "Pending") pendingPQ.removeById(m->requestID, dummy);
        else { processingQueue.removeById(m->requestID, dummy); syncTask2ReleaseResource(m->parcelID, m->requestID, relRes, relNote); }

        ParcelNodeType* p = findParcelById(m->parcelID);
        string prevP = p ? p->parcelStatus : "Pending";
        m->requestStatus = "Cancelled";
        m->assignedResourceID = "";
        if (!trimStr(reason).empty()) m->requestDetails = trimStr(reason);
        if (p) p->parcelStatus = "Cancelled";

        syncTask2UpdateParcel(m->parcelID, "Cancelled", m->serviceType);
        syncTask2RecordActivity(m->parcelID, m->requestID, relRes, "Cancellation",
                                trimStr(staffID).empty() ? "STF005" : toUpperStr(trimStr(staffID)),
                                prevP, "Cancelled", prevReq, "Cancelled",
                                relRes.empty() ? "" : "Occupied", relRes.empty() ? "" : "Available",
                                trimStr(reason).empty() ? "Request cancelled" : trimStr(reason), false);
        saveToCSV();
        return {true, "Cancelled " + m->requestID + " (was " + prevReq + "). Parcel " + m->parcelID + " marked Cancelled."};
    }

    void displayActiveRequests(bool reverseOrder = false) const {
        pendingPQ.displayQueue(reverseOrder);
        processingQueue.displayQueue();
    }

    void displayNextRequestDecision() const {
        pendingPQ.displayNextDecision();
    }

    void displayArchivedRequests() const {
        cout << "\n=== COMPLETED, CANCELLED & RETURNED REQUESTS (RECURSIVE REVERSE PRINT - CH. 8) ===\n";
        cout << "+" << string(10, '-') << "+" << string(9, '-') << "+" << string(22, '-') << "+"
             << string(23, '-') << "+" << string(13, '-') << "+" << string(19, '-') << "+" << string(32, '-') << "+\n";
        int shown = 0;
        printArchivedRecursive(head, shown);
        cout << "+" << string(10, '-') << "+" << string(9, '-') << "+" << string(22, '-') << "+"
             << string(23, '-') << "+" << string(13, '-') << "+" << string(19, '-') << "+" << string(32, '-') << "+\n";
        cout << "  Total Archived Requests: " << shown << "\n";
    }

    static void runExceptionVerificationSuite() {
        cout << "\n=== TASK 2 AUTOMATED EXCEPTION VERIFICATION SUITE ===\n";
        ServiceRequestManager sb;
        cout << "1. Empty Queue Dispatch      : " << (!sb.startProcessingRequest("").ok ? "PASS" : "FAIL") << "\n";
        sb.loadFromCSV();
        cout << "2. Invalid Parcel ID ('BAD') : " << (!sb.createServiceRequest("BAD", "", "", "Recipient Collection", "", "STF001").ok ? "PASS" : "FAIL") << "\n";
        cout << "3. Wrong Recipient ID Check  : " << (!sb.createServiceRequest("P1020", "REC999", "", "Recipient Collection", "", "STF001").ok ? "PASS" : "FAIL") << "\n";
        cout << "4. Duplicate Active Request  : " << (!sb.createServiceRequest("P1001", "REC001", "Alicia Tan", "Recipient Collection", "", "STF001").ok ? "PASS" : "FAIL") << "\n";
        cout << "5. Re-process Completed Req  : " << (!sb.startProcessingRequest("REQ2003").ok ? "PASS" : "FAIL") << "\n";
        cout << "6. Equivalent Priority Tie   : " << (hasHigherPriority(*sb.findRequestById("REQ2012"), *sb.findRequestById("REQ2013")) ? "PASS (REQ2012 before REQ2013)" : "FAIL") << "\n";
    }
};

} // namespace task2

#endif
