// PriorityQueue.hpp
// Purpose: a generic priority queue stored as an array-based BINARY HEAP (hand-written, no STL).
//
// How the heap works: the elements live in one array. The element at index i has its parent at
// (i - 1) / 2 and its children at 2i + 1 and 2i + 2, so the array is read as a tree without any
// pointers. The caller supplies a comparator higherPriority(a, b) that returns true when a must come
// out BEFORE b. Heap rule: no element has higher priority than its parent, so the best element is
// always at index 0 and can be read in O(1).
//
// The comparator must define a TOTAL ORDER (for two different elements exactly one of
// higherPriority(a, b) and higherPriority(b, a) is true). Then the extraction order is fully
// deterministic. The parcel comparator (DESIGN.md section 4) guarantees this by ending with the
// unique Parcel ID.
//
// Where it is used: the PENDING parcels (PriorityQueue<Parcel*>). The most urgent parcel (fragile or
// special first, then documents, large, standard, returns last; earlier arrival first inside a
// level) is chosen in O(log n) instead of scanning the whole list.
//
// T must be default-constructible and copyable; remove() and contains() also need operator== on T.
#pragma once

#include <climits>
#include <new>   // std::bad_alloc, caught only in grow()

namespace task1 {

template <typename T>
class PriorityQueue {
public:
    typedef bool (*HigherPriorityFn)(const T& a, const T& b);   // true if a must come out BEFORE b

    // initialCapacity < 1 is raised to 1. The array doubles automatically when it fills up.
    explicit PriorityQueue(HigherPriorityFn higherPriority, int initialCapacity = 16)
        : m_data(nullptr), m_size(0), m_capacity(initialCapacity < 1 ? 1 : initialCapacity),
          m_higherPriority(higherPriority) {
        m_data = new T[m_capacity];
    }
    ~PriorityQueue() { delete[] m_data; }
    PriorityQueue(const PriorityQueue&) = delete;
    PriorityQueue& operator=(const PriorityQueue&) = delete;

    // Adds item. Returns: false only if the array could not grow (out of memory); the queue is
    // then unchanged.   O(log n) amortised: sift-up costs at most the tree height, and the O(n)
    // doubling copy happens rarely enough to average out to O(1) per insert.
    bool insert(const T& item) {
        if (m_size == m_capacity && !grow()) {
            return false;
        }
        m_data[m_size] = item;   // put it in the first free slot at the bottom of the tree...
        siftUp(m_size);          // ...then float it up until its parent is not worse than it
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

    // Removes the first element found that == item (e.g. a cancelled parcel). Returns: false if absent.
    // O(n) to find it (the heap is not ordered for searching) + O(log n) to repair the heap.
    bool remove(const T& item) {
        int index = indexOf(item);
        if (index < 0) {
            return false;
        }
        --m_size;
        if (index != m_size) {
            m_data[index] = m_data[m_size];   // fill the hole with the last element
            // The last element came from a different branch, so it can be better than its new parent
            // (it must move UP) or worse than its new children (it must move DOWN). Only one of the
            // two calls changes anything, so calling both is safe and covers both cases.
            siftUp(index);
            siftDown(index);
        }
        return true;
    }

    bool contains(const T& item) const { return indexOf(item) >= 0; }   // O(n)

    int size() const { return m_size; }            // O(1)
    bool isEmpty() const { return m_size == 0; }   // O(1)
    void clear() { m_size = 0; }                   // O(1): the array is kept for reuse

    // Returns a new[] array with every element in extraction order (best first) and sets count.
    // The caller must delete[] it. Returns nullptr with count = 0 when empty. This queue is NOT changed:
    // a temporary copy of the heap is emptied instead.   O(n log n)
    T* toSortedArray(int& count) const {
        count = 0;
        if (m_size == 0) {
            return nullptr;
        }
        PriorityQueue<T> copy(m_higherPriority, m_size);
        for (int i = 0; i < m_size; ++i) {
            copy.m_data[i] = m_data[i];   // an exact copy of a valid heap array is a valid heap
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
                break;   // parent is at least as good: the heap rule holds again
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
                break;   // no children: nothing below to compare with
            }
            int best = left;
            const int right = left + 1;
            if (right < m_size && m_higherPriority(m_data[right], m_data[left])) {
                best = right;   // pick the better of the two children
            }
            if (!m_higherPriority(m_data[best], m_data[i])) {
                break;   // neither child is better than the element: the heap rule holds again
            }
            swapItems(i, best);
            i = best;
        }
    }

    // Doubles the array: allocate a bigger one, copy, free the old one. Returns: false if memory ran out
    // (the queue keeps working with its old array). std::bad_alloc is caught HERE ONLY, because this
    // is the one place where a caller can sensibly carry on after an allocation failure.   O(n)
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
