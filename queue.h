#pragma once
#include <cstddef>
#include <vector>

// Queue (first in, first out) built on a linked list with head and tail pointers.
// enqueue / dequeue: O(1). Used for the test-drive booking line.
template <typename T>
class Queue {
    struct Node {
        T value;
        Node* next;
    };

    Node* head = nullptr;      // front of the line (served first)
    Node* tail = nullptr;      // back of the line (newest)
    size_t count = 0;

public:
    Queue() = default;
    ~Queue() { clear(); }
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    void enqueue(const T& value) {
        Node* n = new Node{value, nullptr};
        if (tail) tail->next = n;
        else head = n;
        tail = n;
        count++;
    }

    // removes the front item into out; returns false if the queue is empty
    bool dequeue(T& out) {
        if (!head) return false;
        Node* n = head;
        out = n->value;
        head = n->next;
        if (!head) tail = nullptr;
        delete n;
        count--;
        return true;
    }

    size_t size() const { return count; }
    bool empty() const { return count == 0; }

    // copy of the items, front of the line first
    std::vector<T> toVector() const {
        std::vector<T> out;
        for (Node* n = head; n; n = n->next) out.push_back(n->value);
        return out;
    }

    void clear() {
        T tmp;
        while (dequeue(tmp)) {}
    }
};
