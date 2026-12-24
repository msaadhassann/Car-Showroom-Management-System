#pragma once
#include <cstddef>

template <typename T>
class Stack {
    T* data;
    size_t cap;
    size_t count;

    void grow() {
        size_t newCap = cap * 2;
        T* bigger = new T[newCap];
        for (size_t i = 0; i < count; i++) bigger[i] = data[i];
        delete[] data;
        data = bigger;
        cap = newCap;
    }

public:
    Stack() : data(new T[8]), cap(8), count(0) {}
    ~Stack() { delete[] data; }
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    void push(const T& value) {
        if (count == cap) grow();
        data[count++] = value;
    }

    bool pop(T& out) {
        if (count == 0) return false;
        out = data[--count];
        return true;
    }

    bool empty() const { return count == 0; }
    size_t size() const { return count; }
    void clear() { count = 0; }
};
