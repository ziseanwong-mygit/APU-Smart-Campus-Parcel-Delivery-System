// LinkedQueue.hpp
// FIFO queue of singly linked nodes (head = oldest, tail = newest). Used for the INTAKE queue: new parcels wait
// here and are sorted strictly in arrival order. A linked list has no fixed size and lets a cancelled parcel leave
// from the middle by re-linking. enqueue/dequeue/peek are O(1); remove/clear are O(n).
#pragma once

namespace task1 {

template <typename T>
class LinkedQueue {
public:
    LinkedQueue() : m_head(nullptr), m_tail(nullptr), m_size(0) {}
    ~LinkedQueue() { clear(); }
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    // Adds at the back.   O(1)
    bool enqueue(const T& value) {
        Node* node = new Node(value);
        if (m_tail == nullptr) {
            m_head = node;
        } else {
            m_tail->next = node;
        }
        m_tail = node;
        ++m_size;
        return true;
    }

    // Removes the front element into out; false if empty.   O(1)
    bool dequeue(T& out) {
        if (m_head == nullptr) {
            return false;
        }
        Node* old = m_head;
        out = old->data;
        m_head = old->next;
        if (m_head == nullptr) {
            m_tail = nullptr;        // the queue just became empty: the tail must not dangle
        }
        delete old;
        --m_size;
        return true;
    }

    // Copies the front element into out without removing it.   O(1)
    bool peek(T& out) const {
        if (m_head == nullptr) {
            return false;
        }
        out = m_head->data;
        return true;
    }

    bool isEmpty() const { return m_size == 0; }
    int size() const { return m_size; }

    // Removes every element.   O(n)
    void clear() {
        while (m_head != nullptr) {
            Node* next = m_head->next;
            delete m_head;
            m_head = next;
        }
        m_tail = nullptr;
        m_size = 0;
    }

    // Removes the FIRST node equal to value (an extension of pure FIFO so a cancelled parcel can leave from any position).   O(n)
    bool remove(const T& value) {
        Node* previous = nullptr;
        Node* current = m_head;
        while (current != nullptr && !(current->data == value)) {
            previous = current;
            current = current->next;
        }
        if (current == nullptr) {
            return false;
        }
        if (previous == nullptr) {
            m_head = current->next;
        } else {
            previous->next = current->next;
        }
        if (current == m_tail) {
            m_tail = previous;           // removing the tail (previous is nullptr if it was the only node)
        }
        delete current;
        --m_size;
        return true;
    }

private:
    struct Node {
        T data;
        Node* next;
        Node(const T& d) : data(d), next(nullptr) {}
    };

    Node* m_head;
    Node* m_tail;
    int m_size;
};

}  // namespace task1
