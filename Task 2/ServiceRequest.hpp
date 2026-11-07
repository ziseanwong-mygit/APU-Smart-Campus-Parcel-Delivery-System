// ServiceRequest.hpp
// Purpose: Task 2 domain model (ServiceRequestRecord, ParcelSnapshot), allowed values,
// field validators, and the multi-factor priority scoring & tie-breaking rules.
// Author: Lim Shu Ye (TP077096)
#ifndef TASK2_SERVICE_REQUEST_HPP
#define TASK2_SERVICE_REQUEST_HPP

#include <string>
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

const int REQUEST_STATUS_COUNT = 5;
const char* const VALID_REQUEST_STATUSES[REQUEST_STATUS_COUNT] = {
    "Pending",
    "Processing",
    "Completed",
    "Cancelled",
    "Returned"
};

// Represents one Service Request record (matches ServiceRequests.csv columns
// plus priority score, arrival sequence, and assigned resource ID).
struct ServiceRequestRecord {
    string requestID;          // Unique ID, e.g. REQ2001
    string parcelID;           // Associated Parcel ID, e.g. P1001 or P001001AA
    string recipientID;        // Recipient ID, e.g. REC001 or R000001
    string recipientName;      // Recipient Name, e.g. Alicia Tan
    string serviceType;        // One of the 5 valid service types
    string requestDateTime;    // Timestamp, e.g. 2026-11-06 09:30
    string requestStatus;      // Pending, Processing, Completed, Cancelled, Returned
    string requestDetails;     // Instructions / counter / delivery notes
    string createdByStaffID;   // Staff ID, e.g. STF001
    string assignedResourceID; // Linked Task 3 Resource ID when Processing
    int priorityScore;         // Computed urgency score (10..55)
    int arrivalSeq;            // Monotonic arrival sequence for FCFS tie-breaking

    ServiceRequestRecord() {
        priorityScore = 0;
        arrivalSeq = 0;
    }
};

// Singly Linked List node for the Master Service Request registry (Chapter 6 & 8)
struct RequestNodeType {
    ServiceRequestRecord info;
    RequestNodeType* link;
};

// Singly Linked List node for the in-memory Parcel lookup table (Chapter 6)
struct ParcelNodeType {
    string parcelID;
    string recipientID;
    string recipientName;
    string companyID;
    string deliveryCompany;
    string parcelType;
    string categoryID;
    string arrivalDateTime;
    string parcelStatus;
    string handlingNotes;
    ParcelNodeType* link;
};

// Operation result returned by Task 2 business logic functions
struct Task2Result {
    bool ok;
    string message;
};

// ---- Simple character & string helpers (Chapters 3-5 style) ----
bool isDigitCharT2(char c);
bool isUpperCharT2(char c);
bool isAlphaCharT2(char c);
string trimStr(const string& s);
string toUpperStr(const string& s);
bool equalsIgnoreCaseStr(const string& a, const string& b);
bool containsIgnoreCaseStr(const string& haystack, const string& needle);
string currentLocalTimestamp();
string fitColumn(const string& text, int width);

// ---- CSV parsing & escaping helpers ----
string csvEscapeField(const string& value);
void parseCSVRow(const string& line, string fields[], int maxFields, int& count);

// ---- ID matching & validation helpers ----
string extractParcelNumericKey(const string& parcelID);
bool sameParcelID(const string& idA, const string& idB);
string extractRecipientNumericKey(const string& recID);
bool sameRecipientID(const string& idA, const string& idB);
bool isValidRequestIDFormat(const string& reqID);
bool isValidParcelIDFormat(const string& parcelID);
bool isValidServiceTypeName(const string& st);
bool isValidRequestStatusName(const string& status);

// ---- Priority Scoring & Tie-Breaking Rules (Task 2 Requirement 3 & 5) ----
int calculatePriorityScore(const string& serviceType,
                           const string& parcelType,
                           const string& requestDetails);
string priorityTierLabel(int score);
bool hasHigherPriority(const ServiceRequestRecord& a, const ServiceRequestRecord& b);

// ---- Cross-Module Integration Hooks (implemented in main.cpp) ----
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

} // namespace task2

#endif
