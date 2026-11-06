// ResourceCircularQueue.cpp
// Purpose: circular queue operations. The key idea is "(index + 1) % MAX_RESOURCES":
// when an index reaches the end of the array it wraps back to 0, so freed slots are reused.
#include "ResourceCircularQueue.hpp"

namespace task3 {

ResourceCircularQueue::ResourceCircularQueue() : front(0), rear(-1), count(0) {}

bool ResourceCircularQueue::isEmpty() const {
    return count == 0;
}

bool ResourceCircularQueue::isFull() const {
    return count == MAX_RESOURCES;
}

int ResourceCircularQueue::size() const {
    return count;
}

bool ResourceCircularQueue::enqueue(const Resource& resource) {
    if (isFull()) {
        return false;
    }
    rear = (rear + 1) % MAX_RESOURCES;   // move rear forward, wrap around at the end
    items[rear] = resource;
    count++;
    return true;
}

bool ResourceCircularQueue::dequeue(Resource& out) {
    if (isEmpty()) {
        return false;
    }
    out = items[front];
    front = (front + 1) % MAX_RESOURCES;  // move front forward, wrap around at the end
    count--;
    return true;
}

Resource* ResourceCircularQueue::peekFront() {
    if (isEmpty()) {
        return nullptr;
    }
    return &items[front];
}

void ResourceCircularQueue::rotate() {
    if (count <= 1) {
        return;   // nothing to rotate
    }
    Resource temp;
    dequeue(temp);   // take from the front ...
    enqueue(temp);   // ... and put it at the rear
}

Resource* ResourceCircularQueue::at(int position) {
    if (position < 0 || position >= count) {
        return nullptr;
    }
    return &items[(front + position) % MAX_RESOURCES];
}

const Resource* ResourceCircularQueue::at(int position) const {
    if (position < 0 || position >= count) {
        return nullptr;
    }
    return &items[(front + position) % MAX_RESOURCES];
}

int ResourceCircularQueue::frontIndex() const {
    return front;
}

int ResourceCircularQueue::rearIndex() const {
    return rear;
}

}  // namespace task3
