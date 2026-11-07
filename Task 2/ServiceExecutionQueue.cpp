// ServiceExecutionQueue.cpp
// Purpose: Implementation of the Linked-Node FIFO Queue (Chapter 10 Slides 14-16).
// Author: Lim Shu Ye (TP077096)
#include "ServiceExecutionQueue.hpp"

namespace task2 {

ServiceExecutionQueue::ServiceExecutionQueue() {
    this->queueFront = NULL;
    this->queueRear = NULL;
    this->count = 0;
}

ServiceExecutionQueue::~ServiceExecutionQueue() {
    clear();
}

bool ServiceExecutionQueue::isEmpty() const {
    return count == 0;
}

int ServiceExecutionQueue::size() const {
    return count;
}

void ServiceExecutionQueue::clear() {
    ExecQueueNode* current = queueFront;
    while (queueFront != NULL) {
        current = queueFront->link;
        delete queueFront;
        queueFront = current;
    }
    queueRear = NULL;
    count = 0;
}

// Adds a new node at queueRear (tail of the linked list) in O(1)
// Matches Chapter 8 Slide 6 (insertAtEnd with tail) & Chapter 10 Slide 14-15 (addQueue)
void ServiceExecutionQueue::addQueue(const ServiceRequestRecord& elem) {
    ExecQueueNode* newNode = new ExecQueueNode;
    newNode->info = elem;
    newNode->link = NULL;

    if (queueFront == NULL) {
        queueFront = queueRear = newNode;
    } else {
        queueRear->link = newNode;
        queueRear = newNode;
    }
    count++;
}

// Removes the first node at queueFront (head of the linked list) in O(1)
// Matches Chapter 8 Slide 9 (deleteFirst) & Chapter 10 Slide 14-15 (deleteQueue)
bool ServiceExecutionQueue::deleteQueue(ServiceRequestRecord& out) {
    if (queueFront == NULL) return false;

    ExecQueueNode* toBeDeleted = queueFront;
    out = toBeDeleted->info;
    queueFront = queueFront->link;

    if (queueFront == NULL) {
        queueRear = NULL;
    }
    delete toBeDeleted;
    count--;
    return true;
}

void ServiceExecutionQueue::enqueue(const ServiceRequestRecord& elem) {
    addQueue(elem);
}

bool ServiceExecutionQueue::dequeue(ServiceRequestRecord& out) {
    return deleteQueue(out);
}

const ServiceRequestRecord* ServiceExecutionQueue::peekFront() const {
    if (queueFront == NULL) return NULL;
    return &queueFront->info;
}

const ServiceRequestRecord* ServiceExecutionQueue::peekRear() const {
    if (queueRear == NULL) return NULL;
    return &queueRear->info;
}

bool ServiceExecutionQueue::removeById(const string& requestID, ServiceRequestRecord& outRemoved) {
    ExecQueueNode* prev = NULL;
    ExecQueueNode* current = queueFront;

    while (current != NULL) {
        if (equalsIgnoreCaseStr(current->info.requestID, requestID)) {
            outRemoved = current->info;
            if (prev == NULL) {
                queueFront = current->link;
            } else {
                prev->link = current->link;
            }
            if (current == queueRear) {
                queueRear = prev;
            }
            delete current;
            count--;
            return true;
        }
        prev = current;
        current = current->link;
    }
    return false;
}

const ServiceRequestRecord* ServiceExecutionQueue::at(int index) const {
    if (index < 0 || index >= count) return NULL;
    ExecQueueNode* current = queueFront;
    for (int i = 0; i < index && current != NULL; ++i) {
        current = current->link;
    }
    return current != NULL ? &current->info : NULL;
}

} // namespace task2
