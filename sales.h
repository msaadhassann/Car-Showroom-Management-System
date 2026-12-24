#pragma once
#include <string>
#include <vector>

struct SaleRecord {
    int id = 0;
    int carId = 0;
    std::string brand;
    std::string model;
    int year = 0;
    long long listPrice = 0;
    long long salePrice = 0;
    std::string buyer;
    std::string date;
};

// Singly linked list with a tail pointer: the sales history.
// append at the end: O(1).   remove a sale by id (for undo): O(n).
class SalesList {
    struct Node {
        SaleRecord rec;
        Node* next;
    };

    Node* head = nullptr;
    Node* tail = nullptr;
    int count = 0;

public:
    SalesList() = default;
    ~SalesList() { clear(); }
    SalesList(const SalesList&) = delete;
    SalesList& operator=(const SalesList&) = delete;

    void append(const SaleRecord& r) {
        Node* n = new Node{r, nullptr};
        if (tail) tail->next = n;
        else head = n;
        tail = n;
        count++;
    }

    bool removeById(int id) {
        Node* prev = nullptr;
        Node* cur = head;
        while (cur) {
            if (cur->rec.id == id) {
                if (prev) prev->next = cur->next;
                else head = cur->next;
                if (cur == tail) tail = prev;
                delete cur;
                count--;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    int size() const { return count; }

    // copy of all sales, oldest first
    std::vector<SaleRecord> toVector() const {
        std::vector<SaleRecord> out;
        for (Node* n = head; n; n = n->next) out.push_back(n->rec);
        return out;
    }

    void clear() {
        while (head) {
            Node* next = head->next;
            delete head;
            head = next;
        }
        tail = nullptr;
        count = 0;
    }
};
