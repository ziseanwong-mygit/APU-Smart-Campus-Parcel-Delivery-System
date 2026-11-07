// ServiceRequestManager.hpp
// Purpose: Task 2 business logic manager combining:
//   1. ServicePriorityQueue (Priority-Ordered Doubly Linked Queue for "Pending" requests)
//   2. ServiceExecutionQueue (Linked FIFO Queue for "Processing" requests)
//   3. Master Singly Linked List with head, tail, and size (Chapter 8 Slide 5-13)
//   4. Parcel Lookup Singly Linked List (Chapter 6)
// Author: Lim Shu Ye (TP077096)
#ifndef TASK2_SERVICE_REQUEST_MANAGER_HPP
#define TASK2_SERVICE_REQUEST_MANAGER_HPP

#include "ServiceRequest.hpp"
#include "ServicePriorityQueue.hpp"
#include "ServiceExecutionQueue.hpp"

namespace task2 {

class ServiceRequestManager {
private:
    ServicePriorityQueue pendingPQ;        // Active "Pending" requests (Priority Queue)
    ServiceExecutionQueue processingQueue; // Active "Processing" requests (FIFO Queue)

    // Master Service Request Singly Linked List (Chapter 8 Slide 5: head, tail, size)
    RequestNodeType* head;
    RequestNodeType* tail;
    int size;

    // Registered Parcel Singly Linked List (Chapter 6 & 8)
    ParcelNodeType* parcelHead;
    ParcelNodeType* parcelTail;
    int parcelSize;

    int nextReqNumber;  // Sequence for auto-generating REQ20XX
    int nextArrivalSeq; // Monotonic counter for FCFS tie-breaking

    // Linked list operations (Chapter 6 Slide 24 & Chapter 8 Slide 6 & Slide 12)
    void clearMasterList();
    void clearParcelList();
    void insertRequestAtEnd(const ServiceRequestRecord& r);
    void insertParcelAtEnd(const ParcelNodeType& p);
    void printArchivedRecursive(RequestNodeType* current, int& shown) const;

public:
    ServiceRequestManager();
    ~ServiceRequestManager();

    // Accessors
    const ServicePriorityQueue& getPendingPriorityQueue() const;
    const ServiceExecutionQueue& getProcessingFIFOQueue() const;
    RequestNodeType* getMasterHead() const;
    ParcelNodeType* getParcelHead() const;
    int getMasterSize() const;
    int getParcelSize() const;

    // Lookup functions (linear traversal as taught in Chapter 6 Slide 17)
    string generateNextRequestID();
    ParcelNodeType* findParcelById(const string& parcelID) const;
    ServiceRequestRecord* findRequestById(const string& reqID) const;
    ServiceRequestRecord* findActiveRequestByParcel(const string& parcelID) const;

    // CSV Persistence & Queue Reconstruction
    void rebuildActiveStructures();
    bool loadFromCSV(const string& parcelsPath = "Parcels.csv",
                     const string& requestsPath = "ServiceRequests.csv");
    void saveToCSV(const string& parcelsPath = "Parcels.csv",
                   const string& requestsPath = "ServiceRequests.csv") const;

    // 1. Create a Service Request
    Task2Result createServiceRequest(const string& customRequestID,
                                     const string& parcelIDInput,
                                     const string& recipientIDInput,
                                     const string& recipientNameInput,
                                     const string& serviceType,
                                     const string& requestDetails,
                                     const string& staffID,
                                     const string& customDateTime = "");

    // 3 & 4. Process Next or Selected Request (Pending -> Processing)
    Task2Result startProcessingRequest(const string& optionalRequestID,
                                       const string& staffID = "STF001");

    // 4 & 5. Complete or Return an In-Progress Request (Processing -> Completed / Returned)
    Task2Result finalizeProcessingRequest(const string& requestIDInput,
                                          const string& verifiedRecipientID,
                                          const string& completionNote,
                                          const string& staffID = "STF001");

    // 2, 4 & 5. Cancel an Active Service Request (Pending / Processing -> Cancelled)
    Task2Result cancelServiceRequest(const string& requestIDInput,
                                     const string& cancelReason,
                                     const string& staffID = "STF005");

    // Display & Reporting helpers
    void displayActiveRequests(bool reversePriorityOrder = false) const;
    void displayNextRequestDecision() const;
    void displaySingleRequestDetails(const ServiceRequestRecord& r) const;
    void displayArchivedRequests(bool newestFirstRecursive = false) const;

    // 5. Automated Exception & Edge-Case Verification Suite
    static void runExceptionVerificationSuite();
};

} // namespace task2

#endif
