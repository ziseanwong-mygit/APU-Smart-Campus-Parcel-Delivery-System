// LinkedStack.hpp
// LIFO stack of singly linked nodes. Used for the COMPLETED-RECORDS history: every parcel that reaches a final
// status is pushed, so the newest record is always on top and "latest first" needs no sorting.
// push/pop/peek are O(1). A stack only gives top access, so forEachTopDown (below) is used to list the history.
#pragma once

namespace task1 {

template <typename T>
class LinkedStack {
public:
    LinkedStack() : m_top(nullptr), m_size(0) {}
    ~LinkedStack() { clear(); }
    LinkedStack(const LinkedStack&) = delete;
    LinkedStack& operator=(const LinkedStack&) = delete;

    // Puts value on top.   O(1)
    bool push(const T& value) {
        Node* node = new Node(value);
        node->next = m_top;
        m_top = node;
        ++m_size;
        return true;
    }

    // Removes the top element into out; false if empty.   O(1)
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

    // Copies the top element into out without removing it.   O(1)
    bool peek(T& out) const {
        if (m_top == nullptr) {
            return false;
        }
        out = m_top->data;
        return true;
    }

    bool isEmpty() const { return m_size == 0; }
    int size() const { return m_size; }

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

// Calls fn on every element from the top (newest) to the bottom, then leaves the stack unchanged.
// How: pop everything into a temporary stack (this reverses the order), then pop it back (reverses again).
// Only push/pop are used, so the LIFO contract holds. O(n) time, O(n) extra space.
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
