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
    rear = (rear + 1) % MAX_RESOURCES;
    items[rear] = resource;
    count++;
    return true;
}

bool ResourceCircularQueue::dequeue(Resource& out) {
    if (isEmpty()) {
        return false;
    }
    out = items[front];
    front = (front + 1) % MAX_RESOURCES;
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
        return;
    }
    Resource temp;
    dequeue(temp);
    enqueue(temp);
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

}
