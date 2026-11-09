// =============================================================================
// FILE: Task 2/ServicePriorityQueue.hpp
// TASK 2: Priority Queue and shared service-request definitions
// Priority Queue: sorted doubly linked list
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
    "Recipient Collection", "Campus Delivery", "Special Handling",
    "Return to Sender", "Re-delivery"
};

const int URGENCY_TYPE_COUNT = 3;
const char* const VALID_URGENCY_TYPES[URGENCY_TYPE_COUNT] = {
    "Emergency", "Scheduled / Retry", "Normal"
};

struct ServiceRequestRecord {
    string requestID;
    string parcelID;
    string recipientID;
    string recipientName;
    string serviceType;
    string urgencyType;
    string requestDateTime;
    string requestStatus;
    string requestDetails;
    string returnReason;
    string cancelReason;
    string createdByStaffID;
    string assignedResourceID;
    int priorityScore;
    int arrivalSeq;
    bool carryOver;

    ServiceRequestRecord()
        : priorityScore(0), arrivalSeq(0), carryOver(false) {}
};

struct RequestNodeType { ServiceRequestRecord info; RequestNodeType* link; };
struct ParcelNodeType {
    string parcelID, recipientID, recipientName, deliveryCompany;
    string parcelType, arrivalDateTime, parcelStatus, remarks;
    string route, lastUpdated;   // Task 1's routing / last-update columns: Task 2 only carries them
    ParcelNodeType* link;
};
struct Task2Result { bool ok; string message; };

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
    time_t now = time(NULL); tm* local = localtime(&now); char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", local);
    return string(buf);
}
inline string fitCol(const string& s, int w) {
    return (int)s.size() <= w ? s : (w > 3 ? s.substr(0, w - 3) + "..." : s.substr(0, w));
}
inline string digitsOnly(const string& s) {
    string d;
    for (size_t i = 0; i < s.size(); ++i) if (isDigitCharT2(s[i])) d += s[i];
    while (d.size() > 1 && d[0] == '0') d.erase(0, 1);
    return d;
}
inline bool sameParcelID(const string& a, const string& b) {
    return toUpperStr(trimStr(a)) == toUpperStr(trimStr(b));
}
inline bool sameRecipientID(const string& a, const string& b) {
    return toUpperStr(trimStr(a)) == toUpperStr(trimStr(b));
}
inline bool isValidParcelIDFormat(const string& id) {
    string u = toUpperStr(trimStr(id));
    if (u.size() != 5 || u[0] != 'P') return false;   // P + exactly 4 digits
    for (size_t i = 1; i < u.size(); ++i) {
        if (!isDigitCharT2(u[i])) return false;
    }
    return true;
}
inline bool isValidServiceType(const string& s) {
    for (int i = 0; i < SERVICE_TYPE_COUNT; ++i) if (s == VALID_SERVICE_TYPES[i]) return true;
    return false;
}
inline bool isValidStaffID(const string& staffID) {
    string id = toUpperStr(trimStr(staffID));
    // Team format: ST + 2 digits, ST01 to ST30 (same as the CSV files and Task 4).
    if (id.size() != 4 || id[0] != 'S' || id[1] != 'T' ||
        !isDigitCharT2(id[2]) || !isDigitCharT2(id[3])) return false;
    int number = (id[2] - '0') * 10 + (id[3] - '0');
    return number >= 1 && number <= 30;
}

inline bool isValidUrgencyType(const string& s) {
    for (int i = 0; i < URGENCY_TYPE_COUNT; ++i) if (s == VALID_URGENCY_TYPES[i]) return true;
    return false;
}

inline int serviceBaseScore(const string& serviceType) {
    if (serviceType == "Special Handling") return 50;
    if (serviceType == "Re-delivery") return 40;
    if (serviceType == "Campus Delivery") return 30;
    if (serviceType == "Recipient Collection") return 20;
    if (serviceType == "Return to Sender") return 10;
    return 0;
}
inline int urgencyBonusScore(const string& urgencyType) {
    if (urgencyType == "Emergency") return 30;
    if (urgencyType == "Scheduled / Retry") return 10;
    return 0;
}
inline int parcelBonusScore(const string& parcelType) {
    string p = toUpperStr(trimStr(parcelType));
    return (p == "FRAGILE PARCEL" || p == "SPECIAL-HANDLING PARCEL" ||
            p == "SPECIAL HANDLING PARCEL") ? 20 : 0;
}
inline int calculatePriorityScore(const string& serviceType, const string& urgencyType,
                                 const string& parcelType, int waitingBonus) {
    return serviceBaseScore(serviceType) + urgencyBonusScore(urgencyType) +
           parcelBonusScore(parcelType) + waitingBonus;
}
// Compatibility overload for older calls. New requests should supply urgency explicitly.
inline int calculatePriorityScore(const string& serviceType, const string& parcelType,
                                 const string&) {
    return calculatePriorityScore(serviceType, "Normal", parcelType, 0);
}

inline bool hasHigherPriority(const ServiceRequestRecord& a, const ServiceRequestRecord& b) {
    if (a.carryOver != b.carryOver) return a.carryOver;
    if (a.priorityScore != b.priorityScore) return a.priorityScore > b.priorityScore;
    if (a.requestDateTime != b.requestDateTime) return a.requestDateTime < b.requestDateTime;
    return a.arrivalSeq < b.arrivalSeq;
}

struct PriorityNode { ServiceRequestRecord info; PriorityNode* next; PriorityNode* prev; };

class ServicePriorityQueue {
public:
    PriorityNode* queueFront;
    PriorityNode* queueRear;
    int count;

    ServicePriorityQueue() : queueFront(NULL), queueRear(NULL), count(0) {}
    ~ServicePriorityQueue() { clear(); }
    bool isEmpty() const { return count == 0; }
    int size() const { return count; }

    void clear() {
        while (queueFront != NULL) {
            PriorityNode* next = queueFront->next;
            delete queueFront; queueFront = next;
        }
        queueRear = NULL; count = 0;
    }
    void enqueue(const ServiceRequestRecord& req) {
        PriorityNode* n = new PriorityNode;
        n->info = req; n->next = NULL; n->prev = NULL;
        if (queueFront == NULL) queueFront = queueRear = n;
        else if (hasHigherPriority(req, queueFront->info)) {
            n->next = queueFront; queueFront->prev = n; queueFront = n;
        } else {
            PriorityNode* pos = queueFront->next;
            while (pos != NULL && !hasHigherPriority(req, pos->info)) pos = pos->next;
            if (pos == NULL) {
                n->prev = queueRear; queueRear->next = n; queueRear = n;
            } else {
                n->next = pos; n->prev = pos->prev;
                pos->prev->next = n; pos->prev = n;
            }
        }
        ++count;
    }
    const ServiceRequestRecord* peekNext() const {
        return queueFront ? &queueFront->info : NULL;
    }
    bool dequeue(ServiceRequestRecord& out) {
        if (!queueFront) return false;
        PriorityNode* n = queueFront; out = n->info; queueFront = n->next;
        if (queueFront) queueFront->prev = NULL; else queueRear = NULL;
        delete n; --count; return true;
    }
    bool removeById(const string& id, ServiceRequestRecord& out) {
        for (PriorityNode* n = queueFront; n; n = n->next) {
            if (toUpperStr(n->info.requestID) == toUpperStr(trimStr(id))) {
                out = n->info;
                if (n->prev) n->prev->next = n->next; else queueFront = n->next;
                if (n->next) n->next->prev = n->prev; else queueRear = n->prev;
                delete n; --count; return true;
            }
        }
        return false;
    }
    void displayQueue(bool reverseOrder = false) const {
        cout << "\n=== PRIORITY QUEUE (PENDING, SCORE >= 45) ===\n";
        if (isEmpty()) { cout << "  [Empty] No Pending requests in Priority Queue.\n"; return; }
        cout << left << setw(6) << "Rank" << setw(10) << "Req ID" << setw(9) << "Parcel"
             << setw(21) << "Recipient" << setw(22) << "Service" << setw(7) << "Score"
             << setw(18) << "Request Time" << "Batch\n" << string(105, '-') << "\n";
        int rank = reverseOrder ? count : 1;
        for (PriorityNode* n = reverseOrder ? queueRear : queueFront; n;
             n = reverseOrder ? n->prev : n->next) {
            const ServiceRequestRecord& r = n->info;
            cout << left << setw(6) << rank << setw(10) << r.requestID << setw(9) << r.parcelID
                 << setw(21) << fitCol(r.recipientName, 19) << setw(22) << fitCol(r.serviceType, 20)
                 << setw(7) << r.priorityScore << setw(18) << r.requestDateTime
                 << (r.carryOver ? "Carry-over" : "New") << "\n";
            rank += reverseOrder ? -1 : 1;
        }
    }
    void displayNextDecision() const {
        cout << "\n=== NEXT PRIORITY REQUEST ===\n";
        const ServiceRequestRecord* r = peekNext();
        if (!r) { cout << "  No Pending request currently qualifies for the Priority Queue.\n"; return; }
        cout << "  Request: " << r->requestID << " | Parcel: " << r->parcelID
             << " | Score: " << r->priorityScore << " | "
             << (r->carryOver ? "Carry-over batch" : "New request batch") << "\n";
        cout << "  Ordering: carry-over first, higher score, earlier RequestDateTime, then arrival sequence.\n";
    }
};

} // namespace task2
#endif
