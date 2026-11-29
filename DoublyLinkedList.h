#pragma once
// Custom doubly linked list (used for delivery history).

template <typename T>
class DoublyLinkedList {
public:
    struct Node {
        T data;
        Node* prev;
        Node* next;
        Node(const T& d) : data(d), prev(nullptr), next(nullptr) {}
    };

    DoublyLinkedList() : head_(nullptr), tail_(nullptr), count_(0) {}
    ~DoublyLinkedList() { clear(); }
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    void pushBack(const T& v) {                        // O(1)
        Node* n = new Node(v);
        n->prev = tail_;
        if (tail_) tail_->next = n; else head_ = n;
        tail_ = n;
        ++count_;
    }
    void pushFront(const T& v) {                       // O(1)
        Node* n = new Node(v);
        n->next = head_;
        if (head_) head_->prev = n; else tail_ = n;
        head_ = n;
        ++count_;
    }
    bool popBack(T& out) {                             // O(1)
        if (!tail_) return false;
        Node* n = tail_;
        out = n->data;
        tail_ = n->prev;
        if (tail_) tail_->next = nullptr; else head_ = nullptr;
        delete n;
        --count_;
        return true;
    }
    bool popFront(T& out) {                            // O(1)
        if (!head_) return false;
        Node* n = head_;
        out = n->data;
        head_ = n->next;
        if (head_) head_->prev = nullptr; else tail_ = nullptr;
        delete n;
        --count_;
        return true;
    }
    template <typename F>
    void forEach(F f) const {                          // oldest -> newest
        for (Node* c = head_; c; c = c->next) f(c->data);
    }
    template <typename F>
    void forEachReverse(F f) const {                   // newest -> oldest
        for (Node* c = tail_; c; c = c->prev) f(c->data);
    }
    void clear() {
        while (head_) { Node* n = head_; head_ = n->next; delete n; }
        tail_ = nullptr;
        count_ = 0;
    }
    int size() const { return count_; }
    bool empty() const { return count_ == 0; }

private:
    Node* head_;
    Node* tail_;
    int count_;
};
