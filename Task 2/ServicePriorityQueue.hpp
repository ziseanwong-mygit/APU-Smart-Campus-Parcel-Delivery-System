// ServicePriorityQueue.hpp
// Purpose: Compulsory Data Structure 1 - Manual Priority Queue implemented using a
// Priority-Ordered Doubly Linked List (Chapters 6, 8 & 10 of CT077-3-2-DSTR lectures).
//
// Why a Priority-Ordered Doubly Linked Queue?
// - Directly combines Chapter 10 (Slide 5 & Slide 15 & Slide 36: Priority Queue concept +
//   Linked Queue with queueFront, queueRear, count, next, prev/back) and Chapter 8
//   (Slides 14-21: Doubly Linked List insertion before 'beforeThis' and bidirectional traversal).
// - On enqueue(), the new node is inserted in exact priority order (walking from queueFront
//   until beforeThis has lower priority).
// - Because the highest-priority node is always at queueFront:
//     * peekNext() is O(1) constant time!
//     * dequeue() (extractNext) is O(1) constant time!
//     * Equivalent Processing Conditions tie-breaking (FCFS) is preserved automatically!
//     * Traversing from queueFront -> queueRear (Highest to Lowest) or queueRear -> queueFront
//       (Lowest to Highest, via prev pointers) requires zero array cloning!
// Author: Lim Shu Ye (TP077096)
#ifndef TASK2_SERVICE_PRIORITY_QUEUE_HPP
#define TASK2_SERVICE_PRIORITY_QUEUE_HPP

#include "ServiceRequest.hpp"

namespace task2 {

// Doubly Linked Node for the Priority Queue (matches Chapter 8 Slide 15 & Chapter 10 Slide 36)
struct PriorityQueueNode {
    ServiceRequestRecord info;
    PriorityQueueNode* next;
    PriorityQueueNode* prev; // Also called 'back' in Chapter 10 Class Activity 2
};

class ServicePriorityQueue {
private:
    PriorityQueueNode* queueFront; // Highest-priority node (head of list)
    PriorityQueueNode* queueRear;  // Lowest-priority node (tail of list)
    int count;                     // Number of pending requests stored

public:
    ServicePriorityQueue();
    ~ServicePriorityQueue();

    bool isEmpty() const;
    int size() const;
    void clear();

    // Enqueues a new pending request into its sorted priority position: O(n)
    void enqueue(const ServiceRequestRecord& req);

    // Peeks at the highest-priority request at queueFront without removing it: O(1)
    const ServiceRequestRecord* peekNext() const;

    // Peeks at the lowest-priority request at queueRear without removing it: O(1)
    const ServiceRequestRecord* peekRear() const;

    // Removes and outputs the highest-priority request from queueFront: O(1)
    bool extractNext(ServiceRequestRecord& out);

    // Removes a specific request by Request ID (e.g. when cancelled or manually chosen): O(n)
    bool removeById(const string& requestID, ServiceRequestRecord& removedOut);

    // Checks if the second item in the queue shares the exact same priorityScore as queueFront
    // (O(1) check since the linked list is already sorted by priority!).
    bool findEquivalentCompetitor(ServiceRequestRecord& outCompetitor) const;

    // Accesses the i-th node from queueFront (0 = highest priority) for table display
    const ServiceRequestRecord* atFromFront(int index) const;

    // Accesses the i-th node from queueRear (0 = lowest priority, using prev pointer!)
    const ServiceRequestRecord* atFromRear(int index) const;
};

} // namespace task2

#endif
