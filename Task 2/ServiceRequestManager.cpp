// ServiceRequestManager.cpp
// Purpose: Implementation of Task 2 business logic, CSV persistence, linked list
// operations, and the automated exception verification suite.
// Author: Lim Shu Ye (TP077096)
#include "ServiceRequestManager.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cstdlib>

namespace task2 {

ServiceRequestManager::ServiceRequestManager() {
    this->head = NULL;
    this->tail = NULL;
    this->size = 0;
    this->parcelHead = NULL;
    this->parcelTail = NULL;
    this->parcelSize = 0;
    this->nextReqNumber = 2020;
    this->nextArrivalSeq = 1;
}

ServiceRequestManager::~ServiceRequestManager() {
    clearMasterList();
    clearParcelList();
}

// Clearing a Singly Linked List properly to avoid memory leaks (Chapter 6 Slide 24)
void ServiceRequestManager::clearMasterList() {
    RequestNodeType* current = head;
    while (head != NULL) {
        current = current->link;
        delete head;
        head = current;
    }
    tail = NULL;
    size = 0;
}

void ServiceRequestManager::clearParcelList() {
    ParcelNodeType* current = parcelHead;
    while (parcelHead != NULL) {
        current = current->link;
        delete parcelHead;
        parcelHead = current;
    }
    parcelTail = NULL;
    parcelSize = 0;
}

// O(1) insertion at the end of a Singly Linked List using tail pointer (Chapter 8 Slide 6)
void ServiceRequestManager::insertRequestAtEnd(const ServiceRequestRecord& r) {
    RequestNodeType* newNode = new RequestNodeType;
    newNode->info = r;
    newNode->link = NULL;
    if (head == NULL) {
        head = tail = newNode;
    } else {
        tail->link = newNode;
        tail = newNode;
    }
    size++;
}

void ServiceRequestManager::insertParcelAtEnd(const ParcelNodeType& p) {
    ParcelNodeType* newNode = new ParcelNodeType;
    *newNode = p;
    newNode->link = NULL;
    if (parcelHead == NULL) {
        parcelHead = parcelTail = newNode;
    } else {
        parcelTail->link = newNode;
        parcelTail = newNode;
    }
    parcelSize++;
}

const ServicePriorityQueue& ServiceRequestManager::getPendingPriorityQueue() const {
    return pendingPQ;
}

const ServiceExecutionQueue& ServiceRequestManager::getProcessingFIFOQueue() const {
    return processingQueue;
}

RequestNodeType* ServiceRequestManager::getMasterHead() const {
    return head;
}

ParcelNodeType* ServiceRequestManager::getParcelHead() const {
    return parcelHead;
}

int ServiceRequestManager::getMasterSize() const {
    return size;
}

int ServiceRequestManager::getParcelSize() const {
    return parcelSize;
}

string ServiceRequestManager::generateNextRequestID() {
    while (true) {
        ostringstream oss;
        oss << "REQ" << nextReqNumber++;
        if (findRequestById(oss.str()) == NULL) {
            return oss.str();
        }
    }
}

ParcelNodeType* ServiceRequestManager::findParcelById(const string& parcelID) const {
    ParcelNodeType* current = parcelHead;
    while (current != NULL) {
        if (sameParcelID(current->parcelID, parcelID)) return current;
        current = current->link;
    }
    return NULL;
}

ServiceRequestRecord* ServiceRequestManager::findRequestById(const string& reqID) const {
    RequestNodeType* current = head;
    while (current != NULL) {
        if (equalsIgnoreCaseStr(current->info.requestID, reqID)) return &current->info;
        current = current->link;
    }
    return NULL;
}

ServiceRequestRecord* ServiceRequestManager::findActiveRequestByParcel(const string& parcelID) const {
    RequestNodeType* current = head;
    while (current != NULL) {
        if (sameParcelID(current->info.parcelID, parcelID) &&
            (current->info.requestStatus == "Pending" || current->info.requestStatus == "Processing")) {
            return &current->info;
        }
        current = current->link;
    }
    return NULL;
}

void ServiceRequestManager::rebuildActiveStructures() {
    pendingPQ.clear();
    processingQueue.clear();
    RequestNodeType* current = head;
    while (current != NULL) {
        ParcelNodeType* p = findParcelById(current->info.parcelID);
        string pType = p ? p->parcelType : "Standard Parcel";
        current->info.priorityScore = calculatePriorityScore(
            current->info.serviceType, pType, current->info.requestDetails);
        if (current->info.requestStatus == "Pending") {
            pendingPQ.enqueue(current->info);
        } else if (current->info.requestStatus == "Processing") {
            processingQueue.addQueue(current->info);
        }
        current = current->link;
    }
}

bool ServiceRequestManager::loadFromCSV(const string& parcelsPath,
                                        const string& requestsPath) {
    clearMasterList();
    clearParcelList();
    pendingPQ.clear();
    processingQueue.clear();
    nextArrivalSeq = 1;

    ifstream pFile(parcelsPath.c_str());
    if (!pFile.is_open()) return false;
    string line;
    getline(pFile, line); // Skip CSV header
    while (getline(pFile, line)) {
        if (trimStr(line).empty()) continue;
        string f[16];
        int n = 0;
        parseCSVRow(line, f, 16, n);
        if (n < 10) continue;

        ParcelNodeType p;
        p.parcelID = f[0];
        p.recipientID = f[1];
        p.recipientName = f[2];
        p.companyID = f[3];
        p.deliveryCompany = f[4];
        p.parcelType = f[5];
        p.categoryID = f[6];
        p.arrivalDateTime = f[7];
        p.parcelStatus = f[8];
        p.handlingNotes = f[9];
        p.link = NULL;
        insertParcelAtEnd(p);
    }
    pFile.close();

    ifstream rFile(requestsPath.c_str());
    if (!rFile.is_open()) return false;
    getline(rFile, line); // Skip CSV header
    while (getline(rFile, line)) {
        if (trimStr(line).empty()) continue;
        string f[16];
        int n = 0;
        parseCSVRow(line, f, 16, n);
        if (n < 9) continue;

        ServiceRequestRecord r;
        r.requestID = f[0];
        r.parcelID = f[1];
        r.recipientID = f[2];
        r.recipientName = f[3];
        r.serviceType = f[4];
        r.requestDateTime = f[5];
        r.requestStatus = f[6];
        r.requestDetails = f[7];
        r.createdByStaffID = f[8];
        r.arrivalSeq = nextArrivalSeq++;

        ParcelNodeType* p = findParcelById(r.parcelID);
        string pType = p ? p->parcelType : "Standard Parcel";
        r.priorityScore = calculatePriorityScore(r.serviceType, pType, r.requestDetails);

        if (r.requestID.size() > 3 && toUpperStr(r.requestID.substr(0, 3)) == "REQ") {
            int num = atoi(r.requestID.substr(3).c_str());
            if (num >= nextReqNumber) nextReqNumber = num + 1;
        }
        insertRequestAtEnd(r);
    }
    rFile.close();

    rebuildActiveStructures();
    return true;
}

void ServiceRequestManager::saveToCSV(const string& parcelsPath,
                                      const string& requestsPath) const {
    ofstream rOut(requestsPath.c_str());
    if (rOut.is_open()) {
        rOut << "RequestID,ParcelID,RecipientID,RecipientName,ServiceType,RequestDateTime,RequestStatus,RequestDetails,CreatedByStaffID\n";
        RequestNodeType* current = head;
        while (current != NULL) {
            const ServiceRequestRecord& r = current->info;
            rOut << csvEscapeField(r.requestID) << ","
                 << csvEscapeField(r.parcelID) << ","
                 << csvEscapeField(r.recipientID) << ","
                 << csvEscapeField(r.recipientName) << ","
                 << csvEscapeField(r.serviceType) << ","
                 << csvEscapeField(r.requestDateTime) << ","
                 << csvEscapeField(r.requestStatus) << ","
                 << csvEscapeField(r.requestDetails) << ","
                 << csvEscapeField(r.createdByStaffID) << "\n";
            current = current->link;
        }
        rOut.close();
    }

    ofstream pOut(parcelsPath.c_str());
    if (pOut.is_open()) {
        pOut << "ParcelID,RecipientID,RecipientName,CompanyID,DeliveryCompany,ParcelType,CategoryID,ArrivalDateTime,ParcelStatus,HandlingNotes\n";
        ParcelNodeType* p = parcelHead;
        while (p != NULL) {
            pOut << csvEscapeField(p->parcelID) << ","
                 << csvEscapeField(p->recipientID) << ","
                 << csvEscapeField(p->recipientName) << ","
                 << csvEscapeField(p->companyID) << ","
                 << csvEscapeField(p->deliveryCompany) << ","
                 << csvEscapeField(p->parcelType) << ","
                 << csvEscapeField(p->categoryID) << ","
                 << csvEscapeField(p->arrivalDateTime) << ","
                 << csvEscapeField(p->parcelStatus) << ","
                 << csvEscapeField(p->handlingNotes) << "\n";
            p = p->link;
        }
        pOut.close();
    }
}

// =============================================================================
// 1. CREATE A SERVICE REQUEST
// =============================================================================
Task2Result ServiceRequestManager::createServiceRequest(
    const string& customRequestID,
    const string& parcelIDInput,
    const string& recipientIDInput,
    const string& recipientNameInput,
    const string& serviceType,
    const string& requestDetails,
    const string& staffID,
    const string& customDateTime) {

    string cleanParcelID = trimStr(parcelIDInput);
    if (!isValidParcelIDFormat(cleanParcelID)) {
        return {false, "Invalid Parcel ID format '" + cleanParcelID +
                       "'. Expected P1001 or P000001AA."};
    }
    ParcelNodeType* parcel = findParcelById(cleanParcelID);
    if (parcel == NULL) {
        return {false, "Invalid Parcel ID: Parcel '" + cleanParcelID +
                       "' is not registered in the system."};
    }

    if (parcel->parcelStatus == "Collected" || parcel->parcelStatus == "Returned" ||
        parcel->parcelStatus == "Cancelled" || parcel->parcelStatus == "Missing") {
        return {false, "Invalid operation: Parcel '" + parcel->parcelID +
                       "' is already in terminal/inactive status '" + parcel->parcelStatus + "'."};
    }

    ServiceRequestRecord* existingActive = findActiveRequestByParcel(parcel->parcelID);
    if (existingActive != NULL) {
        return {false, "Duplicate request blocked: Parcel '" + parcel->parcelID +
                       "' already has an active request (" + existingActive->requestID +
                       " - " + existingActive->requestStatus + ")."};
    }

    string reqID = trimStr(customRequestID).empty()
                       ? generateNextRequestID()
                       : toUpperStr(trimStr(customRequestID));
    if (!isValidRequestIDFormat(reqID)) {
        return {false, "Invalid Request ID format '" + reqID + "'. Expected REQ20XX."};
    }
    if (findRequestById(reqID) != NULL) {
        return {false, "Duplicate Request ID: '" + reqID + "' already exists."};
    }

    // Verify Recipient ID & Name against the registered parcel record
    string cleanRecID = trimStr(recipientIDInput);
    string cleanRecName = trimStr(recipientNameInput);
    if (!cleanRecID.empty() && !sameRecipientID(cleanRecID, parcel->recipientID)) {
        return {false, "Incorrect recipient information: Recipient ID '" + cleanRecID +
                       "' does not match Parcel " + parcel->parcelID +
                       "'s registered Recipient ID (" + parcel->recipientID + ")."};
    }
    if (!cleanRecName.empty() && !equalsIgnoreCaseStr(cleanRecName, parcel->recipientName)) {
        return {false, "Incorrect recipient information: Recipient Name '" + cleanRecName +
                       "' does not match Parcel " + parcel->parcelID +
                       "'s registered Recipient Name (" + parcel->recipientName + ")."};
    }

    if (!isValidServiceTypeName(serviceType)) {
        return {false, "Invalid Service Type '" + serviceType + "'."};
    }

    string cleanStaff = trimStr(staffID).empty() ? "STF001" : toUpperStr(trimStr(staffID));
    string cleanDetails = trimStr(requestDetails).empty()
                              ? (serviceType + " requested")
                              : trimStr(requestDetails);

    ServiceRequestRecord rec;
    rec.requestID = reqID;
    rec.parcelID = parcel->parcelID;
    rec.recipientID = parcel->recipientID;
    rec.recipientName = parcel->recipientName;
    rec.serviceType = serviceType;
    rec.requestDateTime = trimStr(customDateTime).empty() ? currentLocalTimestamp() : trimStr(customDateTime);
    rec.requestStatus = "Pending";
    rec.requestDetails = cleanDetails;
    rec.createdByStaffID = cleanStaff;
    rec.arrivalSeq = nextArrivalSeq++;
    rec.priorityScore = calculatePriorityScore(rec.serviceType, parcel->parcelType, rec.requestDetails);

    string prevParcelStatus = parcel->parcelStatus;
    if (parcel->parcelStatus == "Received" || parcel->parcelStatus == "On Hold") {
        parcel->parcelStatus = "Pending";
    }

    insertRequestAtEnd(rec);
    pendingPQ.enqueue(rec);

    // Sync across Task 1/5 and Task 4
    syncTask2UpdateParcel(parcel->parcelID, parcel->parcelStatus, rec.serviceType);
    syncTask2RecordActivity(
        parcel->parcelID, rec.requestID, "",
        "Service Request Creation", cleanStaff,
        prevParcelStatus, parcel->parcelStatus,
        "", "Pending", "", "",
        rec.serviceType + " request created (" + rec.requestDetails + ")",
        true);
    saveToCSV();

    ostringstream msg;
    msg << "Service Request " << rec.requestID << " created for Parcel " << rec.parcelID
        << " (" << rec.recipientName << ") | Service: " << rec.serviceType
        << " | Priority Score: " << rec.priorityScore << " [" << priorityTierLabel(rec.priorityScore)
        << "] | Status: Pending.";
    return {true, msg.str()};
}

// =============================================================================
// 3 & 4. PROCESS NEXT (OR SELECTED) SERVICE REQUEST (Pending -> Processing)
// =============================================================================
Task2Result ServiceRequestManager::startProcessingRequest(const string& optionalRequestID,
                                                          const string& staffID) {
    if (pendingPQ.isEmpty()) {
        if (!optionalRequestID.empty()) {
            ServiceRequestRecord* existing = findRequestById(optionalRequestID);
            if (existing != NULL && existing->requestStatus != "Pending") {
                return {false, "Invalid service operation: Request '" + existing->requestID +
                               "' is already in '" + existing->requestStatus +
                               "' status and cannot be dispatched from Pending."};
            }
        }
        return {false, "Empty active Pending queue: There are currently no Pending service requests awaiting dispatch."};
    }

    ServiceRequestRecord selected;
    string tieNote;

    if (trimStr(optionalRequestID).empty()) {
        ServiceRequestRecord competitor;
        if (pendingPQ.findEquivalentCompetitor(competitor)) {
            const ServiceRequestRecord* top = pendingPQ.peekNext();
            ostringstream tieOss;
            tieOss << " [Tie-Break Applied: " << top->requestID << " (" << top->requestDateTime
                   << ", seq #" << top->arrivalSeq << ") selected ahead of equivalent-priority "
                   << competitor.requestID << " (" << competitor.requestDateTime
                   << ", seq #" << competitor.arrivalSeq << ") via FCFS rule]";
            tieNote = tieOss.str();
        }
        pendingPQ.extractNext(selected);
    } else {
        ServiceRequestRecord* found = findRequestById(optionalRequestID);
        if (found == NULL) {
            return {false, "Invalid Request ID: '" + optionalRequestID + "' does not exist."};
        }
        if (found->requestStatus == "Completed" || found->requestStatus == "Cancelled" ||
            found->requestStatus == "Returned") {
            return {false, "Attempt to process completed/inactive request blocked: Request '" +
                           found->requestID + "' is already '" + found->requestStatus + "'."};
        }
        if (found->requestStatus == "Processing") {
            return {false, "Request '" + found->requestID +
                           "' is already 'Processing'. Use Option 5 to complete or return it."};
        }
        if (!pendingPQ.removeById(optionalRequestID, selected)) {
            return {false, "Request '" + optionalRequestID + "' is not in the Pending Priority Queue."};
        }
    }

    ServiceRequestRecord* masterRec = findRequestById(selected.requestID);
    ParcelNodeType* parcel = findParcelById(selected.parcelID);
    string prevParcelStatus = parcel ? parcel->parcelStatus : "Pending";
    string newParcelStatus = "Processing";
    if (selected.serviceType == "Recipient Collection") {
        newParcelStatus = "Ready for Collection";
    } else if (selected.serviceType == "Campus Delivery" || selected.serviceType == "Re-delivery") {
        newParcelStatus = "Out for Delivery";
    }

    string resNote = "";
    string assignedRes = syncTask2AssignResource(
        selected.parcelID, selected.requestID, selected.serviceType, resNote);

    selected.requestStatus = "Processing";
    selected.assignedResourceID = assignedRes;
    if (masterRec != NULL) {
        masterRec->requestStatus = "Processing";
        masterRec->assignedResourceID = assignedRes;
    }
    if (parcel != NULL) {
        parcel->parcelStatus = newParcelStatus;
    }

    // Add to the Processing FIFO Queue (Chapter 10 Slide 15 addQueue)
    processingQueue.addQueue(selected);

    syncTask2UpdateParcel(selected.parcelID, newParcelStatus, selected.serviceType);
    syncTask2RecordActivity(
        selected.parcelID, selected.requestID, assignedRes,
        assignedRes.empty() ? "Status Change" : "Resource Assignment",
        trimStr(staffID).empty() ? "STF001" : toUpperStr(trimStr(staffID)),
        prevParcelStatus, newParcelStatus,
        "Pending", "Processing",
        assignedRes.empty() ? "" : "Available",
        assignedRes.empty() ? "" : "Occupied",
        "Dispatched " + selected.requestID + " (" + selected.serviceType + ") for processing" +
            (assignedRes.empty() ? "" : (" at resource " + assignedRes)),
        true);
    saveToCSV();

    ostringstream out;
    out << "Request " << selected.requestID << " (Parcel " << selected.parcelID << " - "
        << selected.serviceType << ", Score " << selected.priorityScore
        << ") moved from Pending -> Processing." << tieNote
        << " | Parcel Status: " << newParcelStatus;
    if (!assignedRes.empty()) {
        out << " | Assigned Resource: " << assignedRes;
    } else if (!resNote.empty()) {
        out << " | Resource Note: " << resNote;
    }
    return {true, out.str()};
}

// =============================================================================
// 4 & 5. COMPLETE OR RETURN AN IN-PROGRESS REQUEST
// =============================================================================
Task2Result ServiceRequestManager::finalizeProcessingRequest(const string& requestIDInput,
                                                             const string& verifiedRecipientID,
                                                             const string& completionNote,
                                                             const string& staffID) {
    string reqID = trimStr(requestIDInput);
    if (reqID.empty()) {
        const ServiceRequestRecord* front = processingQueue.peekFront();
        if (front == NULL) {
            return {false, "Empty Processing FIFO Queue: No requests are currently in 'Processing' state."};
        }
        reqID = front->requestID;
    }

    ServiceRequestRecord* masterRec = findRequestById(reqID);
    if (masterRec == NULL) {
        return {false, "Invalid Request ID: '" + reqID + "' does not exist."};
    }
    if (masterRec->requestStatus == "Completed" || masterRec->requestStatus == "Cancelled" ||
        masterRec->requestStatus == "Returned") {
        return {false, "Attempt to process completed/inactive request blocked: Request '" +
                       masterRec->requestID + "' is already '" + masterRec->requestStatus + "'."};
    }
    if (masterRec->requestStatus == "Pending") {
        return {false, "Invalid service transition: Request '" + masterRec->requestID +
                       "' is still 'Pending'. Dispatch it for processing (Option 4) before completing it."};
    }

    if (masterRec->serviceType != "Return to Sender" && !trimStr(verifiedRecipientID).empty()) {
        if (!sameRecipientID(verifiedRecipientID, masterRec->recipientID)) {
            return {false, "Incorrect collection/recipient verification: Provided Recipient ID '" +
                           trimStr(verifiedRecipientID) + "' does not match registered Recipient ID '" +
                           masterRec->recipientID + "' (" + masterRec->recipientName +
                           "). Handover refused for security."};
        }
    }

    ServiceRequestRecord removedItem;
    processingQueue.removeById(masterRec->requestID, removedItem);

    string finalReqStatus = (masterRec->serviceType == "Return to Sender") ? "Returned" : "Completed";
    string finalParcelStatus = (masterRec->serviceType == "Return to Sender") ? "Returned" : "Collected";
    if (masterRec->serviceType == "Special Handling" &&
        containsIgnoreCaseStr(completionNote, "return")) {
        finalReqStatus = "Returned";
        finalParcelStatus = "Returned";
    }

    ParcelNodeType* parcel = findParcelById(masterRec->parcelID);
    string prevParcelStatus = parcel ? parcel->parcelStatus : "Processing";

    masterRec->requestStatus = finalReqStatus;
    if (!trimStr(completionNote).empty()) {
        masterRec->requestDetails += " | Outcome: " + trimStr(completionNote);
    }
    if (parcel != NULL) {
        parcel->parcelStatus = finalParcelStatus;
    }

    string releasedResID = masterRec->assignedResourceID;
    string releaseNote;
    syncTask2ReleaseResource(masterRec->parcelID, masterRec->requestID, releasedResID, releaseNote);
    masterRec->assignedResourceID = "";

    syncTask2UpdateParcel(masterRec->parcelID, finalParcelStatus, masterRec->serviceType);
    string actType = (finalReqStatus == "Returned") ? "Return" : "Collection Confirmation";
    syncTask2RecordActivity(
        masterRec->parcelID, masterRec->requestID, releasedResID,
        actType,
        trimStr(staffID).empty() ? "STF001" : toUpperStr(trimStr(staffID)),
        prevParcelStatus, finalParcelStatus,
        "Processing", finalReqStatus,
        releasedResID.empty() ? "" : "Occupied",
        releasedResID.empty() ? "" : "Available",
        trimStr(completionNote).empty()
            ? (masterRec->serviceType + " completed for " + masterRec->parcelID)
            : trimStr(completionNote),
        false);
    saveToCSV();

    ostringstream msg;
    msg << "Request " << masterRec->requestID << " (" << masterRec->serviceType
        << ") finalized -> Status: " << finalReqStatus
        << " | Parcel " << masterRec->parcelID << " Status: " << finalParcelStatus;
    if (!releasedResID.empty()) {
        msg << " | Released Resource: " << releasedResID;
    }
    return {true, msg.str()};
}

// =============================================================================
// 2, 4 & 5. CANCEL A SERVICE REQUEST
// =============================================================================
Task2Result ServiceRequestManager::cancelServiceRequest(const string& requestIDInput,
                                                        const string& cancelReason,
                                                        const string& staffID) {
    string reqID = trimStr(requestIDInput);
    if (reqID.empty()) {
        return {false, "Request ID is required to cancel a request."};
    }
    ServiceRequestRecord* masterRec = findRequestById(reqID);
    if (masterRec == NULL) {
        return {false, "Invalid Request ID: '" + reqID + "' does not exist."};
    }
    if (masterRec->requestStatus == "Completed" || masterRec->requestStatus == "Returned") {
        return {false, "Invalid cancellation: Request '" + masterRec->requestID +
                       "' is already '" + masterRec->requestStatus + "' and cannot be cancelled."};
    }
    if (masterRec->requestStatus == "Cancelled") {
        return {false, "Duplicate cancellation blocked: Request '" + masterRec->requestID +
                       "' is already Cancelled."};
    }

    string prevReqStatus = masterRec->requestStatus;
    ServiceRequestRecord dummy;
    if (prevReqStatus == "Pending") {
        pendingPQ.removeById(masterRec->requestID, dummy);
    } else if (prevReqStatus == "Processing") {
        processingQueue.removeById(masterRec->requestID, dummy);
    }

    string releasedResID = masterRec->assignedResourceID;
    string releaseNote;
    if (prevReqStatus == "Processing") {
        syncTask2ReleaseResource(masterRec->parcelID, masterRec->requestID, releasedResID, releaseNote);
    }

    ParcelNodeType* parcel = findParcelById(masterRec->parcelID);
    string prevParcelStatus = parcel ? parcel->parcelStatus : "Pending";
    string newParcelStatus = "Cancelled";

    masterRec->requestStatus = "Cancelled";
    masterRec->assignedResourceID = "";
    if (!trimStr(cancelReason).empty()) {
        masterRec->requestDetails = trimStr(cancelReason);
    }
    if (parcel != NULL) {
        parcel->parcelStatus = newParcelStatus;
    }

    syncTask2UpdateParcel(masterRec->parcelID, newParcelStatus, masterRec->serviceType);
    syncTask2RecordActivity(
        masterRec->parcelID, masterRec->requestID, releasedResID,
        "Cancellation",
        trimStr(staffID).empty() ? "STF005" : toUpperStr(trimStr(staffID)),
        prevParcelStatus, newParcelStatus,
        prevReqStatus, "Cancelled",
        releasedResID.empty() ? "" : "Occupied",
        releasedResID.empty() ? "" : "Available",
        trimStr(cancelReason).empty() ? "Service request cancelled" : trimStr(cancelReason),
        false);
    saveToCSV();

    return {true, "Request " + masterRec->requestID + " (Parcel " + masterRec->parcelID +
                  ") cancelled successfully (was " + prevReqStatus + "). Parcel status updated to Cancelled."};
}

// =============================================================================
// DISPLAY & REPORTING FUNCTIONS (WITH BIDIRECTIONAL & RECURSIVE TRAVERSAL)
// =============================================================================
void ServiceRequestManager::displayActiveRequests(bool reversePriorityOrder) const {
    cout << "\n====================================================================================================================\n";
    if (!reversePriorityOrder) {
        cout << "  ACTIVE SERVICE REQUESTS - PART A: PENDING PRIORITY QUEUE (FRONT -> REAR: HIGHEST TO LOWEST PRIORITY)\n";
    } else {
        cout << "  ACTIVE SERVICE REQUESTS - PART A: PENDING PRIORITY QUEUE (REAR -> FRONT VIA PREV POINTER: LOWEST TO HIGHEST)\n";
    }
    cout << "====================================================================================================================\n";

    if (pendingPQ.isEmpty()) {
        cout << "  [Empty] No Pending service requests in the Priority Queue.\n";
    } else {
        cout << "+" << string(6, '-') << "+" << string(10, '-') << "+" << string(9, '-') << "+"
             << string(20, '-') << "+" << string(23, '-') << "+" << string(8, '-') << "+"
             << string(19, '-') << "+" << string(28, '-') << "+\n";
        cout << "| " << left << setw(4) << "Rank" << " | "
             << setw(8) << "Req ID" << " | "
             << setw(7) << "Parcel" << " | "
             << setw(18) << "Recipient" << " | "
             << setw(21) << "Service Type" << " | "
             << setw(6) << "Score" << " | "
             << setw(17) << "Request Time" << " | "
             << setw(26) << "Details" << " |\n";
        cout << "+" << string(6, '=') << "+" << string(10, '=') << "+" << string(9, '=') << "+"
             << string(20, '=') << "+" << string(23, '=') << "+" << string(8, '=') << "+"
             << string(19, '=') << "+" << string(28, '=') << "+\n";

        int n = pendingPQ.size();
        for (int i = 0; i < n; ++i) {
            const ServiceRequestRecord* r = reversePriorityOrder
                                                ? pendingPQ.atFromRear(i)
                                                : pendingPQ.atFromFront(i);
            if (r == NULL) continue;
            int rankNum = reversePriorityOrder ? (n - i) : (i + 1);
            string recDisplay = r->recipientID + " " + r->recipientName;
            cout << "| " << left << setw(4) << rankNum << " | "
                 << setw(8) << fitColumn(r->requestID, 8) << " | "
                 << setw(7) << fitColumn(r->parcelID, 7) << " | "
                 << setw(18) << fitColumn(recDisplay, 18) << " | "
                 << setw(21) << fitColumn(r->serviceType, 21) << " | "
                 << setw(6) << r->priorityScore << " | "
                 << setw(17) << fitColumn(r->requestDateTime, 17) << " | "
                 << setw(26) << fitColumn(r->requestDetails, 26) << " |\n";
        }
        cout << "+" << string(6, '-') << "+" << string(10, '-') << "+" << string(9, '-') << "+"
             << string(20, '-') << "+" << string(23, '-') << "+" << string(8, '-') << "+"
             << string(19, '-') << "+" << string(28, '-') << "+\n";
        cout << "  Total Pending in Priority-Ordered Doubly Linked Queue: " << n << " request(s)\n";
    }

    cout << "\n====================================================================================================================\n";
    cout << "  ACTIVE SERVICE REQUESTS - PART B: IN-PROGRESS EXECUTION QUEUE (LINKED FIFO QUEUE, STATUS = PROCESSING)\n";
    cout << "====================================================================================================================\n";
    if (processingQueue.isEmpty()) {
        cout << "  [Empty] No requests currently in Processing state.\n";
    } else {
        cout << "+" << string(6, '-') << "+" << string(10, '-') << "+" << string(9, '-') << "+"
             << string(22, '-') << "+" << string(23, '-') << "+" << string(19, '-') << "+"
             << string(35, '-') << "+\n";
        cout << "| " << left << setw(4) << "FIFO" << " | "
             << setw(8) << "Req ID" << " | "
             << setw(7) << "Parcel" << " | "
             << setw(20) << "Recipient" << " | "
             << setw(21) << "Service Type" << " | "
             << setw(17) << "Request Time" << " | "
             << setw(33) << "Details / Assigned Resource" << " |\n";
        cout << "+" << string(6, '=') << "+" << string(10, '=') << "+" << string(9, '=') << "+"
             << string(22, '=') << "+" << string(23, '=') << "+" << string(19, '=') << "+"
             << string(35, '=') << "+\n";
        for (int i = 0; i < processingQueue.size(); ++i) {
            const ServiceRequestRecord* r = processingQueue.at(i);
            if (r == NULL) continue;
            string recDisplay = r->recipientID + " " + r->recipientName;
            string detailCol = r->assignedResourceID.empty()
                                   ? r->requestDetails
                                   : ("[" + r->assignedResourceID + "] " + r->requestDetails);
            cout << "| " << left << setw(4) << (i + 1) << " | "
                 << setw(8) << fitColumn(r->requestID, 8) << " | "
                 << setw(7) << fitColumn(r->parcelID, 7) << " | "
                 << setw(20) << fitColumn(recDisplay, 20) << " | "
                 << setw(21) << fitColumn(r->serviceType, 21) << " | "
                 << setw(17) << fitColumn(r->requestDateTime, 17) << " | "
                 << setw(33) << fitColumn(detailCol, 33) << " |\n";
        }
        cout << "+" << string(6, '-') << "+" << string(10, '-') << "+" << string(9, '-') << "+"
             << string(22, '-') << "+" << string(23, '-') << "+" << string(19, '-') << "+"
             << string(35, '-') << "+\n";
        cout << "  Total Processing in Linked FIFO Queue: " << processingQueue.size() << " request(s)\n";
    }
}

void ServiceRequestManager::displayNextRequestDecision() const {
    cout << "\n====================================================================================================\n";
    cout << "  NEXT SERVICE REQUEST SELECTION & PRIORITY RULE JUSTIFICATION (PRIORITY QUEUE FRONT INSPECTION)\n";
    cout << "====================================================================================================\n";
    const ServiceRequestRecord* nextReq = pendingPQ.peekNext();
    if (nextReq == NULL) {
        cout << "  [EMPTY PRIORITY QUEUE] There are no Pending service requests awaiting dispatch.\n";
        if (!processingQueue.isEmpty()) {
            const ServiceRequestRecord* procFront = processingQueue.peekFront();
            cout << "  Note: The front request in the Processing FIFO Queue awaiting completion is "
                 << procFront->requestID << " (Parcel " << procFront->parcelID << " - "
                 << procFront->serviceType << ").\n";
        }
        return;
    }

    ParcelNodeType* parcel = findParcelById(nextReq->parcelID);
    string parcelType = parcel ? parcel->parcelType : "Standard Parcel";

    cout << "  >> SELECTED NEXT REQUEST TO HANDLE : " << nextReq->requestID << " (at queueFront)\n";
    cout << "  --------------------------------------------------------------------------------------------------\n";
    cout << "  Parcel ID          : " << nextReq->parcelID << " (" << parcelType << ")\n";
    cout << "  Recipient          : " << nextReq->recipientID << " - " << nextReq->recipientName << "\n";
    cout << "  Service Type       : " << nextReq->serviceType << "\n";
    cout << "  Request Date/Time  : " << nextReq->requestDateTime << " (Arrival Sequence #" << nextReq->arrivalSeq << ")\n";
    cout << "  Current Status     : " << nextReq->requestStatus << "\n";
    cout << "  Request Details    : " << nextReq->requestDetails << "\n";
    cout << "  Created By Staff   : " << nextReq->createdByStaffID << "\n";
    cout << "  --------------------------------------------------------------------------------------------------\n";
    cout << "  PRIORITY SCORE & SELECTION RULE JUSTIFICATION:\n";
    cout << "  * Computed Priority Score : " << nextReq->priorityScore << " pts -> "
         << priorityTierLabel(nextReq->priorityScore) << "\n";
    cout << "  * Team Priority Hierarchy : Special Handling (50) > Re-delivery (40) > Campus Delivery (30)\n";
    cout << "                              > Recipient Collection (20) > Return to Sender (10), plus +5 pts\n";
    cout << "                              urgency boost for Fragile/Special-Handling or urgent inspection.\n";

    ServiceRequestRecord competitor;
    if (pendingPQ.findEquivalentCompetitor(competitor)) {
        cout << "  * EQUIVALENT PROCESSING CONDITION DETECTED (queueFront vs queueFront->next):\n";
        cout << "    Another active request (" << competitor.requestID << " for Parcel " << competitor.parcelID
             << ") shares the exact same priority score (" << competitor.priorityScore << " pts).\n";
        if (nextReq->requestDateTime != competitor.requestDateTime) {
            cout << "    -> Resolved by Tie-Breaker #1 (Earlier Request Timestamp / FCFS): "
                 << nextReq->requestID << " (" << nextReq->requestDateTime << ") arrived before "
                 << competitor.requestID << " (" << competitor.requestDateTime << ").\n";
        } else {
            cout << "    -> Resolved by Tie-Breaker #2 (Identical Timestamp '" << nextReq->requestDateTime
                 << "', Monotonic Sequence Order): " << nextReq->requestID << " (Seq #"
                 << nextReq->arrivalSeq << ") was registered before " << competitor.requestID
                 << " (Seq #" << competitor.arrivalSeq << ").\n";
        }
    } else {
        cout << "  * Unique Top Priority     : No other Pending request holds a score >= "
             << nextReq->priorityScore << " pts.\n";
    }
    cout << "====================================================================================================\n";
}

void ServiceRequestManager::displaySingleRequestDetails(const ServiceRequestRecord& r) const {
    ParcelNodeType* p = findParcelById(r.parcelID);
    ostringstream scoreText;
    scoreText << r.priorityScore << " pts - " << priorityTierLabel(r.priorityScore);

    cout << "\n+------------------------------------------------------------------------------------------+\n";
    cout << "|                                 SERVICE REQUEST DETAILS                                  |\n";
    cout << "+----------------------------+-------------------------------------------------------------+\n";
    cout << "| " << left << setw(26) << "Request ID"         << " | " << setw(59) << r.requestID << " |\n";
    cout << "| " << left << setw(26) << "Parcel ID"          << " | " << setw(59) << r.parcelID << " |\n";
    cout << "| " << left << setw(26) << "Parcel Category"    << " | " << setw(59) << (p ? p->parcelType : "N/A") << " |\n";
    cout << "| " << left << setw(26) << "Current Parcel St." << " | " << setw(59) << (p ? p->parcelStatus : "N/A") << " |\n";
    cout << "| " << left << setw(26) << "Recipient ID"       << " | " << setw(59) << r.recipientID << " |\n";
    cout << "| " << left << setw(26) << "Recipient Name"     << " | " << setw(59) << r.recipientName << " |\n";
    cout << "| " << left << setw(26) << "Service Type"       << " | " << setw(59) << r.serviceType << " |\n";
    cout << "| " << left << setw(26) << "Priority Score"     << " | " << setw(59) << scoreText.str() << " |\n";
    cout << "| " << left << setw(26) << "Request Date/Time"  << " | " << setw(59) << r.requestDateTime << " |\n";
    cout << "| " << left << setw(26) << "Request Status"     << " | " << setw(59) << r.requestStatus << " |\n";
    cout << "| " << left << setw(26) << "Assigned Resource"  << " | " << setw(59) << (r.assignedResourceID.empty() ? "None / Released" : r.assignedResourceID) << " |\n";
    cout << "| " << left << setw(26) << "Created By Staff"   << " | " << setw(59) << r.createdByStaffID << " |\n";
    cout << "| " << left << setw(26) << "Request Details"    << " | " << setw(59) << fitColumn(r.requestDetails, 59) << " |\n";
    cout << "+----------------------------+-------------------------------------------------------------+\n";
}

// Recursive reverse traversal of Singly Linked List (exact algorithm from Chapter 8 Slide 12: printRecursive)
void ServiceRequestManager::printArchivedRecursive(RequestNodeType* current, int& shown) const {
    if (current != NULL) {
        printArchivedRecursive(current->link, shown); // Visit remaining items first
        const ServiceRequestRecord& r = current->info;
        if (r.requestStatus == "Completed" || r.requestStatus == "Cancelled" || r.requestStatus == "Returned") {
            string recText = r.recipientID + " " + r.recipientName;
            cout << "| " << left << setw(8) << fitColumn(r.requestID, 8) << " | "
                 << setw(7) << fitColumn(r.parcelID, 7) << " | "
                 << setw(20) << fitColumn(recText, 20) << " | "
                 << setw(21) << fitColumn(r.serviceType, 21) << " | "
                 << setw(11) << fitColumn(r.requestStatus, 11) << " | "
                 << setw(17) << fitColumn(r.requestDateTime, 17) << " | "
                 << setw(30) << fitColumn(r.requestDetails, 30) << " |\n";
            ++shown;
        }
    }
}

void ServiceRequestManager::displayArchivedRequests(bool newestFirstRecursive) const {
    cout << "\n====================================================================================================================\n";
    if (newestFirstRecursive) {
        cout << "  COMPLETED, CANCELLED & RETURNED SERVICE REQUESTS (NEWEST-FIRST VIA RECURSIVE REVERSE TRAVERSAL - CH. 8)\n";
    } else {
        cout << "  COMPLETED, CANCELLED & RETURNED SERVICE REQUESTS (CHRONOLOGICAL ARCHIVE)\n";
    }
    cout << "====================================================================================================================\n";
    int shown = 0;
    cout << "+" << string(10, '-') << "+" << string(9, '-') << "+" << string(22, '-') << "+"
         << string(23, '-') << "+" << string(13, '-') << "+" << string(19, '-') << "+"
         << string(32, '-') << "+\n";
    cout << "| " << left << setw(8) << "Req ID" << " | "
         << setw(7) << "Parcel" << " | "
         << setw(20) << "Recipient" << " | "
         << setw(21) << "Service Type" << " | "
         << setw(11) << "Status" << " | "
         << setw(17) << "Request Time" << " | "
         << setw(30) << "Resolution Details" << " |\n";
    cout << "+" << string(10, '=') << "+" << string(9, '=') << "+" << string(22, '=') << "+"
         << string(23, '=') << "+" << string(13, '=') << "+" << string(19, '=') << "+"
         << string(32, '=') << "+\n";

    if (newestFirstRecursive) {
        printArchivedRecursive(head, shown);
    } else {
        RequestNodeType* current = head;
        while (current != NULL) {
            const ServiceRequestRecord& r = current->info;
            if (r.requestStatus == "Completed" || r.requestStatus == "Cancelled" || r.requestStatus == "Returned") {
                string recText = r.recipientID + " " + r.recipientName;
                cout << "| " << left << setw(8) << fitColumn(r.requestID, 8) << " | "
                     << setw(7) << fitColumn(r.parcelID, 7) << " | "
                     << setw(20) << fitColumn(recText, 20) << " | "
                     << setw(21) << fitColumn(r.serviceType, 21) << " | "
                     << setw(11) << fitColumn(r.requestStatus, 11) << " | "
                     << setw(17) << fitColumn(r.requestDateTime, 17) << " | "
                     << setw(30) << fitColumn(r.requestDetails, 30) << " |\n";
                ++shown;
            }
            current = current->link;
        }
    }
    cout << "+" << string(10, '-') << "+" << string(9, '-') << "+" << string(22, '-') << "+"
         << string(23, '-') << "+" << string(13, '-') << "+" << string(19, '-') << "+"
         << string(32, '-') << "+\n";
    cout << "  Total Completed / Cancelled / Returned records: " << shown << "\n";
}

void ServiceRequestManager::runExceptionVerificationSuite() {
    cout << "\n====================================================================================================\n";
    cout << "  TASK 2 AUTOMATED EXCEPTION & EDGE-CASE VERIFICATION SUITE (SECTION 5 REQUIREMENTS)\n";
    cout << "====================================================================================================\n";

    ServiceRequestManager sandbox;

    cout << "\n[Test 1] Handling an Empty Set of Active Requests:\n";
    Task2Result r1 = sandbox.startProcessingRequest("");
    cout << "  -> Dispatch on empty Priority Queue : " << (r1.ok ? "FAIL" : "PASS")
         << " (" << r1.message << ")\n";
    Task2Result r1b = sandbox.finalizeProcessingRequest("", "", "");
    cout << "  -> Complete on empty FIFO Queue     : " << (r1b.ok ? "FAIL" : "PASS")
         << " (" << r1b.message << ")\n";

    sandbox.loadFromCSV();

    cout << "\n[Test 2] Handling Invalid Parcel ID & Non-Existent Request ID:\n";
    Task2Result r2a = sandbox.createServiceRequest("", "BAD_ID", "REC001", "Alicia Tan",
                                                   "Recipient Collection", "Test", "STF001");
    cout << "  -> Malformed Parcel ID ('BAD_ID')   : " << (r2a.ok ? "FAIL" : "PASS")
         << " (" << r2a.message << ")\n";
    Task2Result r2b = sandbox.createServiceRequest("", "P9999", "REC001", "Alicia Tan",
                                                   "Recipient Collection", "Test", "STF001");
    cout << "  -> Non-existent Parcel ('P9999')    : " << (r2b.ok ? "FAIL" : "PASS")
         << " (" << r2b.message << ")\n";
    Task2Result r2c = sandbox.startProcessingRequest("REQ9999");
    cout << "  -> Non-existent Request ('REQ9999') : " << (r2c.ok ? "FAIL" : "PASS")
         << " (" << r2c.message << ")\n";

    cout << "\n[Test 3] Handling Incorrect Recipient / Collection Verification:\n";
    Task2Result r3a = sandbox.createServiceRequest("", "P1020", "REC999", "Wrong Person",
                                                   "Recipient Collection", "Counter pickup", "STF001");
    cout << "  -> Mismatched Recipient on Creation : " << (r3a.ok ? "FAIL" : "PASS")
         << " (" << r3a.message << ")\n";
    Task2Result r3b = sandbox.finalizeProcessingRequest("REQ2019", "REC001", "Attempt pickup with wrong ID");
    cout << "  -> Mismatched Recipient at Pickup   : " << (r3b.ok ? "FAIL" : "PASS")
         << " (" << r3b.message << ")\n";

    cout << "\n[Test 4] Handling Duplicate Active Request & Already-Collected Parcel:\n";
    Task2Result r4a = sandbox.createServiceRequest("", "P1001", "REC001", "Alicia Tan",
                                                   "Recipient Collection", "Duplicate test", "STF001");
    cout << "  -> Duplicate Active Request (P1001) : " << (r4a.ok ? "FAIL" : "PASS")
         << " (" << r4a.message << ")\n";
    Task2Result r4b = sandbox.createServiceRequest("", "P1003", "REC003", "Mei Wong",
                                                   "Campus Delivery", "Already collected parcel", "STF001");
    cout << "  -> Request on Collected Parcel      : " << (r4b.ok ? "FAIL" : "PASS")
         << " (" << r4b.message << ")\n";

    cout << "\n[Test 5] Preventing Re-Processing of Completed or Cancelled Requests:\n";
    Task2Result r5a = sandbox.startProcessingRequest("REQ2003");
    cout << "  -> Re-dispatch Completed REQ2003    : " << (r5a.ok ? "FAIL" : "PASS")
         << " (" << r5a.message << ")\n";
    Task2Result r5b = sandbox.finalizeProcessingRequest("REQ2004", "REC004", "Try completing cancelled");
    cout << "  -> Complete Cancelled REQ2004       : " << (r5b.ok ? "FAIL" : "PASS")
         << " (" << r5b.message << ")\n";
    Task2Result r5c = sandbox.cancelServiceRequest("REQ2004", "Already cancelled");
    cout << "  -> Cancel Already-Cancelled REQ2004 : " << (r5c.ok ? "FAIL" : "PASS")
         << " (" << r5c.message << ")\n";

    cout << "\n[Test 6] Deterministic Tie-Breaking Under Equivalent Processing Conditions:\n";
    cout << "  -> Inspecting REQ2012 (P1012, Re-delivery, 2026-11-06 15:05, Score 45) vs\n"
         << "     REQ2013 (P1013, Re-delivery, 2026-11-06 15:05, Score 45):\n";
    bool req12Wins = hasHigherPriority(
        *sandbox.findRequestById("REQ2012"), *sandbox.findRequestById("REQ2013"));
    cout << "  -> Comparator Result: " << (req12Wins ? "PASS (REQ2012 ordered before REQ2013 via Arrival Sequence #12 < #13)" : "FAIL") << "\n";
    cout << "====================================================================================================\n";
}

} // namespace task2
