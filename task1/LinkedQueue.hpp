// LinkedQueue.hpp
// Purpose: a generic FIFO queue built from singly linked nodes (hand-written, no STL container).
//
// Invariant: m_head points to the oldest node, m_tail to the newest, m_size counts the nodes.
// Empty queue <=> m_head == nullptr && m_tail == nullptr && m_size == 0.
//
// Where it is used: the INTAKE queue (LinkedQueue<Parcel*>). Newly registered parcels wait here and
// are sorted strictly in the order they arrived, which is fair when many parcels arrive at once.
//
// Why a linked list and not an array: enqueue and dequeue never shift elements, the queue grows
// without a fixed limit, and removing a cancelled parcel from the middle is just re-linking a node.
#pragma once

namespace task1 {

template <typename T>
class LinkedQueue {
public:
    LinkedQueue() : m_head(nullptr), m_tail(nullptr), m_size(0) {}
    ~LinkedQueue() { clear(); }
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    // Adds value at the back. Returns: true (a linked queue is never "full").   O(1)
    bool enqueue(const T& value) {
        Node* node = new Node(value);
        if (m_tail == nullptr) {
            m_head = node;           // first element: head and tail are the same node
        } else {
            m_tail->next = node;
        }
        m_tail = node;
        ++m_size;
        return true;
    }

    // Removes the front element into out. Returns: false (out untouched) if the queue is empty.   O(1)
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

    // Copies the front element into out WITHOUT removing it. Returns: false if empty.   O(1)
    bool peek(T& out) const {
        if (m_head == nullptr) {
            return false;
        }
        out = m_head->data;
        return true;
    }

    bool isEmpty() const { return m_size == 0; }   // O(1)
    int size() const { return m_size; }            // O(1)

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

    // Removes the FIRST node whose data == value (needs operator== on T).
    // Returns: false if no node matches.   O(n)
    // This is a deliberate extension of a pure FIFO: a cancelled or deleted parcel must be able to
    // leave the intake queue from any position (design decision D2: eager removal).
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
            m_head = current->next;      // removing the head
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

    // True if some element == value.   O(n)
    bool contains(const T& value) const {
        for (Node* node = m_head; node != nullptr; node = node->next) {
            if (node->data == value) {
                return true;
            }
        }
        return false;
    }

    // Calls fn(const T&) on every element from front to back. Read-only: the queue is not changed,
    // so it is safe for display code.   O(n)
    template <typename Fn>
    void forEach(Fn fn) const {
        for (Node* node = m_head; node != nullptr; node = node->next) {
            fn(node->data);
        }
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
