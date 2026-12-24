#pragma once
#include <cstddef>
#include <utility>
#include <vector>

// Min-heap stored in an array: the smallest item is always at index 0.
// push / pop: O(log n).   build from n items: O(n).
// Items need operator<.
template <typename T>
class MinHeap {
    std::vector<T> a;

    void siftUp(size_t i) {
        while (i > 0) {
            size_t parent = (i - 1) / 2;
            if (a[i] < a[parent]) { std::swap(a[i], a[parent]); i = parent; }
            else break;
        }
    }

    void siftDown(size_t i) {
        size_t n = a.size();
        for (;;) {
            size_t left = 2 * i + 1, right = 2 * i + 2, smallest = i;
            if (left < n && a[left] < a[smallest]) smallest = left;
            if (right < n && a[right] < a[smallest]) smallest = right;
            if (smallest == i) break;
            std::swap(a[i], a[smallest]);
            i = smallest;
        }
    }

public:
    void push(const T& value) {
        a.push_back(value);
        siftUp(a.size() - 1);
    }

    // removes the smallest item into out; returns false if the heap is empty
    bool pop(T& out) {
        if (a.empty()) return false;
        out = a[0];
        a[0] = a.back();
        a.pop_back();
        if (!a.empty()) siftDown(0);
        return true;
    }

    // replaces the contents with items and arranges them into a heap in O(n)
    void build(const std::vector<T>& items) {
        a = items;
        for (size_t i = a.size() / 2; i-- > 0;) siftDown(i);
    }

    size_t size() const { return a.size(); }
    bool empty() const { return a.empty(); }
};
