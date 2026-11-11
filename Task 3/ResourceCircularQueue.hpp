#pragma once

#include "Resource.hpp"

namespace task3 {

constexpr int MAX_RESOURCES = 20;

class ResourceCircularQueue {
public:
    ResourceCircularQueue();

    bool isEmpty() const;
    bool isFull() const;
    int size() const;

    bool enqueue(const Resource& resource);

    bool dequeue(Resource& out);

    Resource* peekFront();

    void rotate();

    Resource* at(int position);
    const Resource* at(int position) const;

    int frontIndex() const;
    int rearIndex() const;

private:
    Resource items[MAX_RESOURCES];
    int front;
    int rear;
    int count;
};

}
