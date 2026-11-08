// ResourceCircularQueue.hpp
// Purpose: a fixed-size CIRCULAR QUEUE of Resource records (array based, no STL containers).
//
// Why a circular queue?  Resources are used again and again in rotation (round-robin):
// the resource at the FRONT is checked first; after it is given a job it moves to the REAR,
// so the next job goes to the next resource and work is shared fairly.
// "Moving front to rear" in a circular array is just two index changes - nothing is shifted.
#pragma once

#include "Resource.hpp"

namespace task3 {

constexpr int MAX_RESOURCES = 20;   // capacity of the circular array (team dataset has 10, room for 10 more)

class ResourceCircularQueue {
public:
    ResourceCircularQueue();

    bool isEmpty() const;   // O(1)
    bool isFull() const;    // O(1)
    int size() const;       // O(1)

    // Adds a resource at the rear. Returns false when the queue is full.   O(1)
    bool enqueue(const Resource& resource);

    // Removes the resource at the front into 'out'. Returns false when the queue is empty.   O(1)
    bool dequeue(Resource& out);

    // Returns the front resource without removing it, or nullptr when empty.   O(1)
    Resource* peekFront();

    // Moves the front resource to the rear (one round-robin step).   O(1)
    void rotate();

    // Returns the resource at 'position' counted from the front (0 = front),
    // or nullptr when position is out of range.   O(1)
    Resource* at(int position);
    const Resource* at(int position) const;

    // Real array indexes of front and rear (shown on screen to help trace the queue).
    int frontIndex() const;
    int rearIndex() const;

private:
    Resource items[MAX_RESOURCES];
    int front;   // array index of the first element
    int rear;    // array index of the last element
    int count;   // number of elements stored
};

}  // namespace task3
