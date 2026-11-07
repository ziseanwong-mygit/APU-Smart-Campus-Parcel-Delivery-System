// CircularQueue.hpp
// Purpose: a generic fixed-capacity FIFO queue stored in a ring (circular) array.
//
// Invariant: the elements are m_data[m_front], m_data[m_front+1], ... wrapping around to index 0 after
// the last slot; m_count of them are in use (0 <= m_count <= m_capacity). The next free slot is
// (m_front + m_count) % m_capacity. Nothing is ever shifted: only the indexes move.
//
// Full vs empty: this class keeps an explicit COUNT. The alternative is to leave one slot unused so
// that "front == rear" can only mean empty; that wastes a slot and makes the index maths harder to
// read. With a count, empty is m_count == 0 and full is m_count == m_capacity - easy to explain.
//
// Where it is used: the RECENT-REGISTRATIONS buffer (CircularQueue<Parcel*>) behind the "last N
// registrations" view. When the buffer is full the oldest entry is overwritten, so memory stays
// bounded however many parcels are registered.
//
// T must be default-constructible and copyable (the array is created with new T[capacity]).
#pragma once

namespace task1 {

template <typename T>
class CircularQueue {
public:
    // capacity < 1 is raised to 1 so the queue always has at least one slot.
    explicit CircularQueue(int capacity)
        : m_data(nullptr), m_capacity(capacity < 1 ? 1 : capacity), m_front(0), m_count(0) {
        m_data = new T[m_capacity];
    }
    ~CircularQueue() { delete[] m_data; }
    CircularQueue(const CircularQueue&) = delete;
    CircularQueue& operator=(const CircularQueue&) = delete;

    // Adds value at the back. Returns: false (nothing changed) if the queue is full.   O(1)
    bool enqueue(const T& value) {
        if (isFull()) {
            return false;
        }
        m_data[(m_front + m_count) % m_capacity] = value;
        ++m_count;
        return true;
    }

    // Adds value at the back; if the queue is full, the OLDEST element is dropped first, so the queue
    // always keeps the newest m_capacity elements.   O(1)
    void enqueueOverwrite(const T& value) {
        if (isFull()) {
            m_front = (m_front + 1) % m_capacity;   // forget the oldest: its slot becomes the free slot
            --m_count;
        }
        m_data[(m_front + m_count) % m_capacity] = value;
        ++m_count;
    }

    // Removes the front (oldest) element into out. Returns: false (out untouched) if empty.   O(1)
    bool dequeue(T& out) {
        if (isEmpty()) {
            return false;
        }
        out = m_data[m_front];
        m_front = (m_front + 1) % m_capacity;
        --m_count;
        return true;
    }

    // Copies the front (oldest) element into out WITHOUT removing it. Returns: false if empty.   O(1)
    bool peek(T& out) const {
        if (isEmpty()) {
            return false;
        }
        out = m_data[m_front];
        return true;
    }

    // Copies the element at logicalIndex (0 = oldest/front, size()-1 = newest) into out without
    // removing anything. Returns: false if logicalIndex is outside 0..size()-1.   O(1)
    bool getAt(int logicalIndex, T& out) const {
        if (logicalIndex < 0 || logicalIndex >= m_count) {
            return false;
        }
        out = m_data[(m_front + logicalIndex) % m_capacity];
        return true;
    }

    bool isEmpty() const { return m_count == 0; }          // O(1)
    bool isFull() const { return m_count == m_capacity; }  // O(1)
    int size() const { return m_count; }                   // O(1)
    int capacity() const { return m_capacity; }            // O(1)

    // Removes every element (the array is kept for reuse).   O(1)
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
