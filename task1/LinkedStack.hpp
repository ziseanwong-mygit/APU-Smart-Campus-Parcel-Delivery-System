// LinkedStack.hpp
// Purpose: a generic LIFO stack built from singly linked nodes (hand-written, no STL container).
//
// Invariant: m_top points to the most recently pushed node (nullptr when empty); each node points to
// the one pushed before it; m_size counts the nodes.
//
// Where it is used: the COMPLETED-RECORDS history (LinkedStack<ArchiveEntry>). Every time a parcel
// reaches a final status (collected, returned, missing, cancelled) its record is pushed, so the most
// recent record is always on top and "latest first" reports need no sorting.
//
// A stack's contract is top-only access, so there is no iterator. To show the whole history the free
// function forEachTopDown (below) is used.
#pragma once

namespace task1 {

template <typename T>
class LinkedStack {
public:
    LinkedStack() : m_top(nullptr), m_size(0) {}
    ~LinkedStack() { clear(); }
    LinkedStack(const LinkedStack&) = delete;
    LinkedStack& operator=(const LinkedStack&) = delete;

    // Puts value on top. Returns: true (a linked stack is never "full").   O(1)
    bool push(const T& value) {
        Node* node = new Node(value);
        node->next = m_top;
        m_top = node;
        ++m_size;
        return true;
    }

    // Removes the top element into out. Returns: false (out untouched) if the stack is empty.   O(1)
    bool pop(T& out) {
        if (m_top == nullptr) {
            return false;
        }
        Node* old = m_top;
        out = old->data;
        m_top = old->next;
        delete old;
        --m_size;
        return true;
    }

    // Copies the top element into out WITHOUT removing it. Returns: false if empty.   O(1)
    bool peek(T& out) const {
        if (m_top == nullptr) {
            return false;
        }
        out = m_top->data;
        return true;
    }

    bool isEmpty() const { return m_size == 0; }   // O(1)
    int size() const { return m_size; }            // O(1)

    // Removes every element.   O(n)
    void clear() {
        while (m_top != nullptr) {
            Node* next = m_top->next;
            delete m_top;
            m_top = next;
        }
        m_size = 0;
    }

private:
    struct Node {
        T data;
        Node* next;
        Node(const T& d) : data(d), next(nullptr) {}
    };

    Node* m_top;
    int m_size;
};

// Calls fn(const T&) on every element of the stack from the top (newest) down to the bottom (oldest),
// then leaves the stack exactly as it was.
//
// How: pop everything into a temporary stack while calling fn - the temporary stack now holds the
// elements in REVERSE order - then pop the temporary stack back onto the original. Reversing twice
// restores the original order, and only push/pop are used, so the LIFO contract is never broken.
// Time O(n), extra space O(n) (the temporary stack's nodes).
template <typename T, typename Fn>
void forEachTopDown(LinkedStack<T>& stack, Fn fn) {
    LinkedStack<T> temporary;
    T item;
    while (stack.pop(item)) {
        fn(item);
        temporary.push(item);
    }
    while (temporary.pop(item)) {
        stack.push(item);
    }
}

}  // namespace task1
