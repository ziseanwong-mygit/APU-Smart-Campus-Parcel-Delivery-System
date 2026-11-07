// ServiceExecutionQueue.hpp
// Purpose: Compulsory Data Structure 2 - Manual FIFO Queue implemented using Linked Nodes
// (Chapter 10 Slides 14-16: "Queues using Linked Nodes").
//
// Why a Linked FIFO Queue for Processing Requests?
// - Once a request has been selected from the Priority Queue and assigned to a counter or
//   delivery personnel ("Processing" status), it joins the active Execution Queue.
// - Standard counter pickups and active dispatches are completed in First-In, First-Out (FIFO)
//   order (added at queueRear in O(1), removed from queueFront in O(1)), while also supporting
//   removeById() if a specific delivery finishes early or is cancelled.
// Author: Lim Shu Ye (TP077096)
#ifndef TASK2_SERVICE_EXECUTION_QUEUE_HPP
#define TASK2_SERVICE_EXECUTION_QUEUE_HPP

#include "ServiceRequest.hpp"

namespace task2 {

// Linked Queue Node (matches Chapter 10 Slide 15: class NodeType { info; link; })
struct ExecQueueNode {
    ServiceRequestRecord info;
    ExecQueueNode* link;
};

class ServiceExecutionQueue {
private:
    ExecQueueNode* queueFront; // Queue's first node (head) - Chapter 10 Slide 15
    ExecQueueNode* queueRear;  // Queue's last node (tail)  - Chapter 10 Slide 15
    int count;                 // Number of elements in the queue

public:
    ServiceExecutionQueue();
    ~ServiceExecutionQueue();

    bool isEmpty() const;
    int size() const;
    void clear();

    // Standard Queue operations from Chapter 10 Slide 6 & Slide 15:
    void addQueue(const ServiceRequestRecord& elem); // Adds new node to queueRear: O(1)
    bool deleteQueue(ServiceRequestRecord& out);     // Deletes first node at queueFront: O(1)

    // Convenience aliases
    void enqueue(const ServiceRequestRecord& elem);
    bool dequeue(ServiceRequestRecord& out);

    // Returns front / rear element without removing it: O(1)
    const ServiceRequestRecord* peekFront() const;
    const ServiceRequestRecord* peekRear() const;

    // Removes a specific Processing request by ID when completed, returned, or cancelled: O(n)
    bool removeById(const string& requestID, ServiceRequestRecord& outRemoved);

    // Accesses the i-th element from queueFront for table printing
    const ServiceRequestRecord* at(int index) const;
};

} // namespace task2

#endif
