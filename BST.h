#pragma once
#include <string>
// Custom (unbalanced) Binary Search Tree keyed by string (tracking ID).

template <typename V>
class BST {
    struct Node {
        std::string key;
        V val;
        Node* l;
        Node* r;
        Node(const std::string& k, const V& v) : key(k), val(v), l(nullptr), r(nullptr) {}
    };

public:
    BST() : root_(nullptr), size_(0), lastComparisons_(0) {}
    ~BST() { destroy(root_); }
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    bool insert(const std::string& key, const V& val) {      // avg O(log n), worst O(n)
        if (!root_) { root_ = new Node(key, val); ++size_; return true; }
        Node* c = root_;
        for (;;) {
            if (key == c->key) return false;                  // duplicate
            if (key < c->key) {
                if (!c->l) { c->l = new Node(key, val); ++size_; return true; }
                c = c->l;
            } else {
                if (!c->r) { c->r = new Node(key, val); ++size_; return true; }
                c = c->r;
            }
        }
    }
    V* search(const std::string& key) {                      // avg O(log n), worst O(n)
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
    void inorder(F&& f) const { inorderRec(root_, f); }       // sorted order, O(n)
    int height() const { return heightRec(root_); }           // empty tree = 0
    int size() const { return size_; }
    int lastComparisons() const { return lastComparisons_; }

private:
    Node* root_;
    int size_;
    int lastComparisons_;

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
    static int heightRec(Node* n) {
        if (!n) return 0;
        int a = heightRec(n->l), b = heightRec(n->r);
        return 1 + (a > b ? a : b);
    }
};
