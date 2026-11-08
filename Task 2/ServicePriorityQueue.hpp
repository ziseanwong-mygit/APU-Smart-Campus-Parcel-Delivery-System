// =============================================================================
// FILE: Task 2/ServicePriorityQueue.hpp
// MODULE: Task 2 - Priority Queue Module (Pending Requests & Priority Rules)
// AUTHOR: Lim Shu Ye (TP077096)
// SYLLABUS: Chapters 6, 8 & 10 - Priority Queue using Sorted Doubly Linked Nodes
//           (queueFront, queueRear, count, next, prev, beforeThis)
// =============================================================================
#ifndef SERVICE_PRIORITY_QUEUE_HPP
#define SERVICE_PRIORITY_QUEUE_HPP

#include <iostream>
#include <iomanip>
#include <string>
#include <ctime>
#include <cstdlib>

using namespace std;

namespace task2 {

const int SERVICE_TYPE_COUNT = 5;
const char* const VALID_SERVICE_TYPES[SERVICE_TYPE_COUNT] = {
    "Recipient Collection",
    "Campus Delivery",
    "Special Handling",
    "Return to Sender",
    "Re-delivery"
};

// Service Request record matching ServiceRequests.csv
struct ServiceRequestRecord {
    string requestID;
    string parcelID;
    string recipientID;
    string recipientName;
    string serviceType;
    string requestDateTime;
    string requestStatus;
    string requestDetails;
    string createdByStaffID;
    string assignedResourceID;
    int priorityScore;
    int arrivalSeq;

    ServiceRequestRecord() : priorityScore(0), arrivalSeq(0) {}
};

// Singly Linked List nodes for Master Request List & Parcel List (Chapters 6 & 8)
struct RequestNodeType {
    ServiceRequestRecord info;
    RequestNodeType* link;
};

struct ParcelNodeType {
    string parcelID, recipientID, recipientName, companyID, deliveryCompany;
    string parcelType, categoryID, arrivalDateTime, parcelStatus, handlingNotes;
    ParcelNodeType* link;
};

struct Task2Result {
    bool ok;
    string message;
};

// ---- Shared String, ID & Priority Helpers ----
inline bool isDigitCharT2(char c) { return c >= '0' && c <= '9'; }

inline string trimStr(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    return s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}

inline string toUpperStr(const string& s) {
    string out = s;
    for (size_t i = 0; i < out.size(); ++i)
        if (out[i] >= 'a' && out[i] <= 'z') out[i] = out[i] - 'a' + 'A';
    return out;
}

inline string currentLocalTimestamp() {
    time_t now = time(NULL);
    tm* local = localtime(&now);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", local);
    return string(buf);
}

inline string fitCol(const string& s, int w) {
    return (int)s.size() <= w ? s : s.substr(0, w - 3) + "...";
}

inline string digitsOnly(const string& s) {
    string d;
    for (size_t i = 0; i < s.size(); ++i) if (isDigitCharT2(s[i])) d += s[i];
    while (d.size() > 1 && d[0] == '0') d.erase(0, 1);
    return d;
}

inline bool sameParcelID(const string& a, const string& b) {
    return toUpperStr(trimStr(a)) == toUpperStr(trimStr(b)) ||
           (!digitsOnly(a).empty() && digitsOnly(a) == digitsOnly(b));
}

inline bool sameRecipientID(const string& a, const string& b) {
    return toUpperStr(trimStr(a)) == toUpperStr(trimStr(b)) ||
           (!digitsOnly(a).empty() && digitsOnly(a) == digitsOnly(b));
}

inline bool isValidParcelIDFormat(const string& id) {
    string u = toUpperStr(trimStr(id));
    if (u.size() < 5 || u.size() > 7 || u[0] != 'P') return false;   // P + 4-6 digits
    for (size_t i = 1; i < u.size(); ++i) if (!isDigitCharT2(u[i])) return false;
    return true;
}

// Priority Score Rule:
// Special Handling (50) > Re-delivery (40) > Campus Delivery (30) >
// Recipient Collection (20) > Return to Sender (10), +5 urgent/fragile bonus.
inline int calculatePriorityScore(const string& serviceType, const string& parcelType, const string& details) {
    int base = 20;
    if (serviceType == "Special Handling") base = 50;
    else if (serviceType == "Re-delivery") base = 40;
    else if (serviceType == "Campus Delivery") base = 30;
    else if (serviceType == "Recipient Collection") base = 20;
    else if (serviceType == "Return to Sender") base = 10;

    string upDet = toUpperStr(details);
    bool urgent = (parcelType == "Fragile Parcel" || parcelType == "Special-Handling Parcel" ||
                   upDet.find("URGENT") != string::npos || upDet.find("INSPECTION") != string::npos ||
                   upDet.find("EXAM") != string::npos || upDet.find("CALIBRATION") != string::npos);
    return base + (urgent ? 5 : 0);
}

// Equivalent Processing Conditions Tie-Breaker:
// 1. Higher priorityScore first
// 2. Earlier requestDateTime (FCFS)
// 3. Smaller arrivalSeq
inline bool hasHigherPriority(const ServiceRequestRecord& a, const ServiceRequestRecord& b) {
    if (a.priorityScore != b.priorityScore) return a.priorityScore > b.priorityScore;
    if (a.requestDateTime != b.requestDateTime) return a.requestDateTime < b.requestDateTime;
    return a.arrivalSeq < b.arrivalSeq;
}

// =============================================================================
// COMPULSORY DATA STRUCTURE 1: PRIORITY QUEUE (DOUBLY LINKED NODES)
// Reference: Chapter 8 Slides 15-22 & Chapter 10 Class Activity 2
// =============================================================================
struct PriorityNode {
    ServiceRequestRecord info;
    PriorityNode* next;
    PriorityNode* prev;
};

class ServicePriorityQueue {
public:
    PriorityNode* queueFront; // Highest-priority request (head)
    PriorityNode* queueRear;  // Lowest-priority request (tail)
    int count;

    ServicePriorityQueue() : queueFront(NULL), queueRear(NULL), count(0) {}
    ~ServicePriorityQueue() { clear(); }

    bool isEmpty() const { return count == 0; }
    int size() const { return count; }

    // Clear all nodes (Chapter 6 Slide 24)
    void clear() {
        PriorityNode* current = queueFront;
        while (queueFront != NULL) {
            current = queueFront->next;
            delete queueFront;
            queueFront = current;
        }
        queueRear = NULL;
        count = 0;
    }

    // Ordered insertion using 'beforeThis' pointer (Chapter 8 Slides 16-20)
    void enqueue(const ServiceRequestRecord& req) {
        PriorityNode* newNode = new PriorityNode;
        newNode->info = req;
        newNode->next = NULL;
        newNode->prev = NULL;

        if (queueFront == NULL) {
            queueFront = queueRear = newNode;
        } else if (hasHigherPriority(req, queueFront->info)) {
            newNode->next = queueFront;
            queueFront->prev = newNode;
            queueFront = newNode;
        } else {
            PriorityNode* beforeThis = queueFront->next;
            while (beforeThis != NULL && hasHigherPriority(beforeThis->info, req)) {
                beforeThis = beforeThis->next;
            }
            if (beforeThis == NULL) {
                newNode->prev = queueRear;
                queueRear->next = newNode;
                queueRear = newNode;
            } else {
                newNode->next = beforeThis;
                newNode->prev = beforeThis->prev;
                beforeThis->prev = newNode;
                newNode->prev->next = newNode;
            }
        }
        count++;
    }

    // Peek highest-priority request at queueFront: O(1)
    const ServiceRequestRecord* peekNext() const {
        return queueFront != NULL ? &queueFront->info : NULL;
    }

    // Dequeue highest-priority request from queueFront: O(1) (Chapter 8 Slide 9)
    bool dequeue(ServiceRequestRecord& out) {
        if (queueFront == NULL) return false;
        PriorityNode* toBeDeleted = queueFront;
        out = toBeDeleted->info;
        queueFront = queueFront->next;
        if (queueFront == NULL) queueRear = NULL;
        else queueFront->prev = NULL;
        delete toBeDeleted;
        count--;
        return true;
    }

    // Remove a specific request by ID (Chapter 8 Slide 21)
    bool removeById(const string& reqID, ServiceRequestRecord& out) {
        PriorityNode* toDelete = queueFront;
        while (toDelete != NULL) {
            if (toDelete->info.requestID == reqID) {
                out = toDelete->info;
                if (toDelete->prev != NULL) toDelete->prev->next = toDelete->next;
                else queueFront = toDelete->next;
                if (toDelete->next != NULL) toDelete->next->prev = toDelete->prev;
                else queueRear = toDelete->prev;
                delete toDelete;
                count--;
                return true;
            }
            toDelete = toDelete->next;
        }
        return false;
    }

    // Display Pending Priority Queue (Front->Rear or Rear->Front via prev)
    void displayQueue(bool reverseOrder = false) const {
        cout << "\n=== PART A: PENDING PRIORITY QUEUE ("
             << (reverseOrder ? "REAR->FRONT VIA PREV" : "FRONT->REAR") << ") ===\n";
        if (isEmpty()) {
            cout << "  [Empty] No Pending requests in Priority Queue.\n";
            return;
        }
        cout << left << setw(6) << "Rank" << setw(10) << "Req ID" << setw(9) << "Parcel"
             << setw(22) << "Recipient" << setw(22) << "Service Type" << setw(7) << "Score"
             << setw(18) << "Request Time" << "Details\n" << string(118, '-') << "\n";
        int rank = reverseOrder ? count : 1;
        for (PriorityNode* cur = reverseOrder ? queueRear : queueFront;
             cur != NULL; cur = reverseOrder ? cur->prev : cur->next) {
            const ServiceRequestRecord& r = cur->info;
            cout << left << setw(6) << rank << setw(10) << r.requestID << setw(9) << r.parcelID
                 << setw(22) << fitCol(r.recipientID + " " + r.recipientName, 20)
                 << setw(22) << r.serviceType << setw(7) << r.priorityScore
                 << setw(18) << r.requestDateTime << fitCol(r.requestDetails, 26) << "\n";
            rank += reverseOrder ? -1 : 1;
        }
    }

    // Explain Next Priority Request & Tie-Breaking Decision
    void displayNextDecision() const {
        cout << "\n=== NEXT REQUEST TO BE HANDLED (queueFront OF PRIORITY QUEUE) ===\n";
        const ServiceRequestRecord* top = peekNext();
        if (top == NULL) {
            cout << "  [Empty] No Pending requests in Priority Queue.\n";
            return;
        }
        cout << "  Next Request : " << top->requestID << " | Parcel: " << top->parcelID
             << " | Recipient: " << top->recipientID << " (" << top->recipientName << ")\n"
             << "  Service Type : " << top->serviceType << " | Score: " << top->priorityScore
             << " pts | Request Time: " << top->requestDateTime << " (Seq #" << top->arrivalSeq << ")\n"
             << "  Rule Applied : Special Handling(50) > Re-delivery(40) > Campus Delivery(30) > Collection(20) > Return(10), +5 urgent.\n";
        if (queueFront->next != NULL && queueFront->next->info.priorityScore == top->priorityScore) {
            const ServiceRequestRecord& comp = queueFront->next->info;
            cout << "  Tie-Breaker  : Equivalent score (" << top->priorityScore << " pts) with " << comp.requestID
                 << " (" << comp.requestDateTime << ", Seq #" << comp.arrivalSeq << ") -> "
                 << top->requestID << " selected first via FCFS arrival order.\n";
        }
    }
};

} // namespace task2

#endif
