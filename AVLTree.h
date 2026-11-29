#pragma once
#include <string>
// Custom self-balancing AVL tree keyed by string (tracking ID).
// Guarantees height <= ~1.44 log2(n), so search/insert are O(log n) worst case.

template <typename V>
class AVLTree {
    struct Node {
        std::string key;
        V val;
        Node* l;
        Node* r;
        int h;
        Node(const std::string& k, const V& v) : key(k), val(v), l(nullptr), r(nullptr), h(1) {}
    };

public:
    AVLTree() : root_(nullptr), size_(0), rotations_(0), inserted_(false), lastComparisons_(0) {}
    ~AVLTree() { destroy(root_); }
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    bool insert(const std::string& key, const V& val) {      // O(log n)
        inserted_ = false;
        root_ = insertRec(root_, key, val);
        if (inserted_) ++size_;
        return inserted_;
    }
    V* search(const std::string& key) {                      // O(log n)
        lastComparisons_ = 0;
        Node* c = root_;
        while (c) {
            ++lastComparisons_;
            if (key == c->key) return &c->val;
            c = key < c->key ? c->l : c->r;
        }
        return nullptr;
    }
    template <typename F>
    void inorder(F&& f) const { inorderRec(root_, f); }
    int height() const { return ht(root_); }
    int size() const { return size_; }
    int rotations() const { return rotations_; }
    int lastComparisons() const { return lastComparisons_; }

private:
    Node* root_;
    int size_;
    int rotations_;
    bool inserted_;
    int lastComparisons_;

    static int ht(Node* n) { return n ? n->h : 0; }
    static int balance(Node* n) { return n ? ht(n->l) - ht(n->r) : 0; }
    static void update(Node* n) {
        int a = ht(n->l), b = ht(n->r);
        n->h = 1 + (a > b ? a : b);
    }
    static void destroy(Node* n) {
        if (!n) return;
        destroy(n->l);
        destroy(n->r);
        delete n;
    }
    template <typename F>
    static void inorderRec(Node* n, F& f) {
        if (!n) return;
        inorderRec(n->l, f);
        f(n->key, n->val);
        inorderRec(n->r, f);
    }
    Node* rotateRight(Node* y) {
        Node* x = y->l;
        y->l = x->r;
        x->r = y;
        update(y);
        update(x);
        ++rotations_;
        return x;
    }
    Node* rotateLeft(Node* x) {
        Node* y = x->r;
        x->r = y->l;
        y->l = x;
        update(x);
        update(y);
        ++rotations_;
        return y;
    }
    Node* insertRec(Node* n, const std::string& key, const V& val) {
        if (!n) { inserted_ = true; return new Node(key, val); }
        if (key < n->key) n->l = insertRec(n->l, key, val);
        else if (key > n->key) n->r = insertRec(n->r, key, val);
        else { inserted_ = false; return n; }                 // duplicate
        update(n);
        int b = balance(n);
        if (b > 1) {                                          // left heavy
            if (balance(n->l) < 0) n->l = rotateLeft(n->l);   // LR case
            return rotateRight(n);
        }
        if (b < -1) {                                         // right heavy
            if (balance(n->r) > 0) n->r = rotateRight(n->r);  // RL case
            return rotateLeft(n);
        }
        return n;
    }
};
