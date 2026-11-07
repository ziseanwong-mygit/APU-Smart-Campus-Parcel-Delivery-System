// ServicePriorityQueue.cpp
// Purpose: Implementation of the Priority-Ordered Doubly Linked Queue (Chapters 6, 8 & 10).
// Author: Lim Shu Ye (TP077096)
#include "ServicePriorityQueue.hpp"

namespace task2 {

ServicePriorityQueue::ServicePriorityQueue() {
    this->queueFront = NULL;
    this->queueRear = NULL;
    this->count = 0;
}

ServicePriorityQueue::~ServicePriorityQueue() {
    clear();
}

bool ServicePriorityQueue::isEmpty() const {
    return count == 0;
}

int ServicePriorityQueue::size() const {
    return count;
}

// Proper memory cleanup as taught in Chapter 6 Slides 24-25
void ServicePriorityQueue::clear() {
    PriorityQueueNode* current = queueFront;
    while (queueFront != NULL) {
        current = queueFront->next;
        delete queueFront;
        queueFront = current;
    }
    queueRear = NULL;
    count = 0;
}

// Priority-ordered insertion using Doubly Linked List pointers (Chapter 8 Slides 16-20):
// Walks from queueFront while existing nodes have higher priority than 'req'.
// Because hasHigherPriority() uses strict FCFS tie-breaking (earlier timestamp + lower arrivalSeq),
// a newly arriving request with equal priority is automatically placed AFTER earlier equals.
void ServicePriorityQueue::enqueue(const ServiceRequestRecord& req) {
    PriorityQueueNode* newNode = new PriorityQueueNode;
    newNode->info = req;
    newNode->next = NULL;
    newNode->prev = NULL;

    // Case 1: Queue is currently empty (Chapter 8 Slide 16 & Chapter 10 Slide 37)
    if (queueFront == NULL) {
        queueFront = queueRear = newNode;
        count++;
        return;
    }

    // Case 2: New request has higher priority than the current queueFront (insertAtBeginning, Chapter 8 Slide 17)
    if (hasHigherPriority(req, queueFront->info)) {
        newNode->next = queueFront;
        newNode->prev = NULL;
        queueFront->prev = newNode;
        queueFront = newNode;
        count++;
        return;
    }

    // Case 3: Traverse to find 'beforeThis' (the first node with LOWER priority than 'req')
    PriorityQueueNode* beforeThis = queueFront->next;
    while (beforeThis != NULL && hasHigherPriority(beforeThis->info, req)) {
        beforeThis = beforeThis->next;
    }

    // Case 3a: Reached the end -> insert at queueRear (insertAtEnd, Chapter 8 Slide 16)
    if (beforeThis == NULL) {
        newNode->prev = queueRear;
        newNode->next = NULL;
        queueRear->next = newNode;
        queueRear = newNode;
        count++;
        return;
    }

    // Case 3b: Insert in the middle right before 'beforeThis' (Chapter 8 Slide 19)
    newNode->next = beforeThis;
    newNode->prev = beforeThis->prev;
    beforeThis->prev = newNode;
    newNode->prev->next = newNode;
    count++;
}

const ServiceRequestRecord* ServicePriorityQueue::peekNext() const {
    if (queueFront == NULL) return NULL;
    return &queueFront->info;
}

const ServiceRequestRecord* ServicePriorityQueue::peekRear() const {
    if (queueRear == NULL) return NULL;
    return &queueRear->info;
}

// Deletes the highest-priority node at queueFront in O(1) (Chapter 8 Slide 9 & Chapter 10 Slide 38)
bool ServicePriorityQueue::extractNext(ServiceRequestRecord& out) {
    if (queueFront == NULL) return false;

    PriorityQueueNode* toBeDeleted = queueFront;
    out = toBeDeleted->info;

    queueFront = queueFront->next;
    if (queueFront == NULL) {
        queueRear = NULL;
    } else {
        queueFront->prev = NULL;
    }

    delete toBeDeleted;
    count--;
    return true;
}

// Deletes a specific node by Request ID using Doubly Linked List pointer relinking (Chapter 8 Slide 21)
bool ServicePriorityQueue::removeById(const string& requestID, ServiceRequestRecord& removedOut) {
    PriorityQueueNode* toDelete = queueFront;
    while (toDelete != NULL) {
        if (equalsIgnoreCaseStr(toDelete->info.requestID, requestID)) {
            removedOut = toDelete->info;

            if (toDelete->prev != NULL) {
                toDelete->prev->next = toDelete->next;
            } else {
                queueFront = toDelete->next; // Deleting the first node
            }

            if (toDelete->next != NULL) {
                toDelete->next->prev = toDelete->prev;
            } else {
                queueRear = toDelete->prev;  // Deleting the last node
            }

            delete toDelete;
            count--;
            return true;
        }
        toDelete = toDelete->next;
    }
    return false;
}

// Because the linked list is sorted in descending priority order, if any other request shares
// the exact same priorityScore as queueFront, the top competitor is guaranteed to be queueFront->next!
bool ServicePriorityQueue::findEquivalentCompetitor(ServiceRequestRecord& outCompetitor) const {
    if (queueFront == NULL || queueFront->next == NULL) return false;
    if (queueFront->next->info.priorityScore == queueFront->info.priorityScore) {
        outCompetitor = queueFront->next->info;
        return true;
    }
    return false;
}

const ServiceRequestRecord* ServicePriorityQueue::atFromFront(int index) const {
    if (index < 0 || index >= count) return NULL;
    PriorityQueueNode* current = queueFront;
    for (int i = 0; i < index && current != NULL; ++i) {
        current = current->next;
    }
    return current != NULL ? &current->info : NULL;
}

const ServiceRequestRecord* ServicePriorityQueue::atFromRear(int index) const {
    if (index < 0 || index >= count) return NULL;
    PriorityQueueNode* current = queueRear;
    for (int i = 0; i < index && current != NULL; ++i) {
        current = current->prev;
    }
    return current != NULL ? &current->info : NULL;
}

} // namespace task2
