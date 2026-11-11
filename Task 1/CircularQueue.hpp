// CircularQueue.hpp
// Fixed-capacity FIFO stored in a ring array. Used for the "recent registrations" buffer: when it is full the
// oldest entry is overwritten, so memory stays bounded. Only m_front and m_count move (nothing is shifted);
// the next free slot is (m_front + m_count) % m_capacity. An explicit count tells full from empty. All operations O(1).
#pragma once

namespace task1 {

template <typename T>
class CircularQueue {
public:
    explicit CircularQueue(int capacity)
        : m_data(nullptr), m_capacity(capacity < 1 ? 1 : capacity), m_front(0), m_count(0) {
        m_data = new T[m_capacity];
    }
    ~CircularQueue() { delete[] m_data; }
    CircularQueue(const CircularQueue&) = delete;
    CircularQueue& operator=(const CircularQueue&) = delete;

    // Adds at the back; false if the queue is full.   O(1)
    bool enqueue(const T& value) {
        if (isFull()) {
            return false;
        }
        m_data[(m_front + m_count) % m_capacity] = value;
        ++m_count;
        return true;
    }

    // Adds at the back; when full the OLDEST element is dropped first.   O(1)
    void enqueueOverwrite(const T& value) {
        if (isFull()) {
            m_front = (m_front + 1) % m_capacity;
            --m_count;
        }
        m_data[(m_front + m_count) % m_capacity] = value;
        ++m_count;
    }

    // Removes the oldest element into out; false if empty.   O(1)
    bool dequeue(T& out) {
        if (isEmpty()) {
            return false;
        }
        out = m_data[m_front];
        m_front = (m_front + 1) % m_capacity;
        --m_count;
        return true;
    }

    // Copies the oldest element into out without removing it.   O(1)
    bool peek(T& out) const {
        if (isEmpty()) {
            return false;
        }
        out = m_data[m_front];
        return true;
    }

    // Copies the element at logicalIndex (0 = oldest) without removing it.   O(1)
    bool getAt(int logicalIndex, T& out) const {
        if (logicalIndex < 0 || logicalIndex >= m_count) {
            return false;
        }
        out = m_data[(m_front + logicalIndex) % m_capacity];
        return true;
    }

    bool isEmpty() const { return m_count == 0; }
    bool isFull() const { return m_count == m_capacity; }
    int size() const { return m_count; }
    int capacity() const { return m_capacity; }

    // Removes every element (the array is kept).   O(1)
    void clear() {
        m_front = 0;
        m_count = 0;
    }

private:
    T* m_data;
    int m_capacity;
    int m_front;   // index of the oldest element
    int m_count;   // number of elements in use
};

}  // namespace task1
