#pragma once
// Custom singly linked list (used for customer records and adjacency lists).

template <typename T>
class SinglyLinkedList {
public:
    struct Node {
        T data;
        Node* next;
        Node(const T& d) : data(d), next(nullptr) {}
    };

    SinglyLinkedList() : head_(nullptr), tail_(nullptr), count_(0) {}
    ~SinglyLinkedList() { clear(); }
    SinglyLinkedList(const SinglyLinkedList&) = delete;
    SinglyLinkedList& operator=(const SinglyLinkedList&) = delete;

    void pushFront(const T& v) {                       // O(1)
        Node* n = new Node(v);
        n->next = head_;
        head_ = n;
        if (!tail_) tail_ = n;
        ++count_;
    }
    void pushBack(const T& v) {                        // O(1)
        Node* n = new Node(v);
        if (tail_) tail_->next = n; else head_ = n;
        tail_ = n;
        ++count_;
    }
    bool popFront(T& out) {                            // O(1)
        if (!head_) return false;
        Node* n = head_;
        out = n->data;
        head_ = n->next;
        if (!head_) tail_ = nullptr;
        delete n;
        --count_;
        return true;
    }
    bool remove(const T& v) {                          // O(n)
        Node* prev = nullptr;
        for (Node* c = head_; c; prev = c, c = c->next) {
            if (c->data == v) {
                if (prev) prev->next = c->next; else head_ = c->next;
                if (c == tail_) tail_ = prev;
                delete c;
                --count_;
                return true;
            }
        }
        return false;
    }
    bool contains(const T& v) const {                  // O(n)
        for (Node* c = head_; c; c = c->next)
            if (c->data == v) return true;
        return false;
    }
    T* findIf(bool (*pred)(const T&, int), int key) {  // O(n)
        for (Node* c = head_; c; c = c->next)
            if (pred(c->data, key)) return &c->data;
        return nullptr;
    }
    template <typename F>
    void forEach(F f) const {                          // O(n)
        for (Node* c = head_; c; c = c->next) f(c->data);
    }
    void clear() {
        while (head_) { Node* n = head_; head_ = n->next; delete n; }
        tail_ = nullptr;
        count_ = 0;
    }
    Node* head() const { return head_; }
    int size() const { return count_; }
    bool empty() const { return count_ == 0; }

private:
    Node* head_;
    Node* tail_;
    int count_;
};
