// PriorityQueue.hpp
// Priority queue stored as an array-based BINARY HEAP. Used for the PENDING parcels: the most urgent parcel is
// chosen in O(log n) instead of scanning the whole list.
// Layout: element i has its parent at (i - 1) / 2 and children at 2i + 1 and 2i + 2; the best element is always at
// index 0. The caller's comparator higherPriority(a, b) must be a total order (the parcel comparator ends with the
// unique Parcel ID), so the extraction order is deterministic.
#pragma once

#include <climits>
#include <new>   // std::bad_alloc, caught only in grow()

namespace task1 {

template <typename T>
class PriorityQueue {
public:
    typedef bool (*HigherPriorityFn)(const T& a, const T& b);   // true if a must come out BEFORE b

    explicit PriorityQueue(HigherPriorityFn higherPriority, int initialCapacity = 16)
        : m_data(nullptr), m_size(0), m_capacity(initialCapacity < 1 ? 1 : initialCapacity),
          m_higherPriority(higherPriority) {
        m_data = new T[m_capacity];
    }
    ~PriorityQueue() { delete[] m_data; }
    PriorityQueue(const PriorityQueue&) = delete;
    PriorityQueue& operator=(const PriorityQueue&) = delete;

    // Adds item.   O(log n) amortised (sift-up; the array doubles when it is full)
    bool insert(const T& item) {
        if (m_size == m_capacity && !grow()) {
            return false;
        }
        m_data[m_size] = item;
        siftUp(m_size);
        ++m_size;
        return true;
    }

    // Removes the highest-priority element into out. Returns: false (out untouched) if empty.   O(log n)
    bool extractTop(T& out) {
        if (m_size == 0) {
            return false;
        }
        out = m_data[0];
        --m_size;
        if (m_size > 0) {
            m_data[0] = m_data[m_size];   // move the last element to the root...
            siftDown(0);                  // ...and sink it until both children are not better than it
        }
        return true;
    }

    // Copies the highest-priority element into out WITHOUT removing it. Returns: false if empty.   O(1)
    bool peekTop(T& out) const {
        if (m_size == 0) {
            return false;
        }
        out = m_data[0];
        return true;
    }

    // Removes the first element equal to item (e.g. a cancelled parcel).   O(n) to find + O(log n) to repair the heap
    bool remove(const T& item) {
        int index = indexOf(item);
        if (index < 0) {
            return false;
        }
        --m_size;
        if (index != m_size) {
            m_data[index] = m_data[m_size];
            // The moved element may belong higher or lower, so both repairs are called (only one does any work).
            siftUp(index);
            siftDown(index);
        }
        return true;
    }

    int size() const { return m_size; }
    bool isEmpty() const { return m_size == 0; }
    void clear() { m_size = 0; }

    // Returns a new[] array of all elements, best first (the caller delete[]s it). Works on a copy, so the heap is unchanged.   O(n log n)
    T* toSortedArray(int& count) const {
        count = 0;
        if (m_size == 0) {
            return nullptr;
        }
        PriorityQueue<T> copy(m_higherPriority, m_size);
        for (int i = 0; i < m_size; ++i) {
            copy.m_data[i] = m_data[i];
        }
        copy.m_size = m_size;
        T* sorted = new T[m_size];
        for (int i = 0; i < m_size; ++i) {
            copy.extractTop(sorted[i]);
        }
        count = m_size;
        return sorted;
    }

private:
    T* m_data;
    int m_size;
    int m_capacity;
    HigherPriorityFn m_higherPriority;

    // Position of the first element == item, or -1.
    int indexOf(const T& item) const {
        for (int i = 0; i < m_size; ++i) {
            if (m_data[i] == item) {
                return i;
            }
        }
        return -1;
    }

    void swapItems(int i, int j) {
        T temp = m_data[i];
        m_data[i] = m_data[j];
        m_data[j] = temp;
    }

    // Moves the element at i up while it has higher priority than its parent.   O(log n)
    void siftUp(int i) {
        while (i > 0) {
            const int parent = (i - 1) / 2;
            if (!m_higherPriority(m_data[i], m_data[parent])) {
                break;
            }
            swapItems(i, parent);
            i = parent;
        }
    }

    // Moves the element at i down while one of its children has higher priority.   O(log n)
    void siftDown(int i) {
        while (true) {
            const int left = 2 * i + 1;
            if (left >= m_size) {
                break;
            }
            int best = left;
            const int right = left + 1;
            if (right < m_size && m_higherPriority(m_data[right], m_data[left])) {
                best = right;
            }
            if (!m_higherPriority(m_data[best], m_data[i])) {
                break;
            }
            swapItems(i, best);
            i = best;
        }
    }

    // Doubles the array; false if memory ran out (the old array keeps working). std::bad_alloc is caught only here.   O(n)
    bool grow() {
        if (m_capacity > INT_MAX / 2) {
            return false;
        }
        const int newCapacity = m_capacity * 2;
        T* bigger = nullptr;
        try {
            bigger = new T[newCapacity];
        } catch (const std::bad_alloc&) {
            return false;
        }
        for (int i = 0; i < m_size; ++i) {
            bigger[i] = m_data[i];
        }
        delete[] m_data;
        m_data = bigger;
        m_capacity = newCapacity;
        return true;
    }
};

}  // namespace task1
