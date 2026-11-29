#pragma once
// Custom linked-node stack (used for Undo).

template <typename T>
class Stack {
    struct Node {
        T data;
        Node* next;
        Node(const T& d, Node* n) : data(d), next(n) {}
    };

public:
    Stack() : top_(nullptr), count_(0) {}
    ~Stack() { clear(); }
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    void push(const T& v) { top_ = new Node(v, top_); ++count_; }   // O(1)
    bool pop(T& out) {                                              // O(1)
        if (!top_) return false;
        Node* n = top_;
        out = n->data;
        top_ = n->next;
        delete n;
        --count_;
        return true;
    }
    bool peek(T& out) const {
        if (!top_) return false;
        out = top_->data;
        return true;
    }
    void clear() {
        while (top_) { Node* n = top_; top_ = n->next; delete n; }
        count_ = 0;
    }
    bool empty() const { return count_ == 0; }
    int size() const { return count_; }

private:
    Node* top_;
    int count_;
};
