#pragma once
// Custom linked-node FIFO queue (normal deliveries, BFS).

template <typename T>
class Queue {
    struct Node {
        T data;
        Node* next;
        Node(const T& d) : data(d), next(nullptr) {}
    };

public:
    Queue() : front_(nullptr), rear_(nullptr), count_(0) {}
    ~Queue() { clear(); }
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    void enqueue(const T& v) {                         // O(1)
        Node* n = new Node(v);
        if (rear_) rear_->next = n; else front_ = n;
        rear_ = n;
        ++count_;
    }
    void enqueueFront(const T& v) {                    // O(1), used by undo to restore order
        Node* n = new Node(v);
        n->next = front_;
        front_ = n;
        if (!rear_) rear_ = n;
        ++count_;
    }
    bool dequeue(T& out) {                             // O(1)
        if (!front_) return false;
        Node* n = front_;
        out = n->data;
        front_ = n->next;
        if (!front_) rear_ = nullptr;
        delete n;
        --count_;
        return true;
    }
    bool peek(T& out) const {
        if (!front_) return false;
        out = front_->data;
        return true;
    }
    template <typename F>
    void forEach(F f) const {                          // front -> rear
        for (Node* c = front_; c; c = c->next) f(c->data);
    }
    void clear() {
        while (front_) { Node* n = front_; front_ = n->next; delete n; }
        rear_ = nullptr;
        count_ = 0;
    }
    bool empty() const { return count_ == 0; }
    int size() const { return count_; }

private:
    Node* front_;
    Node* rear_;
    int count_;
};
