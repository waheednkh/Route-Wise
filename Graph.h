#pragma once
#include <iostream>
#include <iomanip>
#include <string>
#include "SinglyLinkedList.h"
// City road network: undirected weighted graph with BOTH representations.
//  - adjacency list  : array of custom singly linked lists
//  - adjacency matrix: flat dynamic int array (0 = no road; weights are > 0)

struct Edge {
    int to;
    int weight;
    bool operator==(const Edge& o) const { return to == o.to && weight == o.weight; }
};

class Graph {
public:
    Graph() : n_(0), cap_(0), edges_(0), names_(nullptr), adj_(nullptr), matrix_(nullptr) {
        grow(8);
    }
    ~Graph() {
        for (int i = 0; i < n_; ++i) delete adj_[i];
        delete[] adj_;
        delete[] names_;
        delete[] matrix_;
    }
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    // Returns the new vertex index, or -1 if the name already exists / is empty.
    int addLocation(const std::string& name) {
        if (name.empty() || indexOf(name) >= 0) return -1;
        if (n_ == cap_) grow(cap_ * 2);
        names_[n_] = name;
        adj_[n_] = new SinglyLinkedList<Edge>();
        return n_++;
    }
    // Adds (or updates) an undirected road. Returns false on invalid input.
    bool addRoad(int a, int b, int w) {
        if (a < 0 || b < 0 || a >= n_ || b >= n_ || a == b || w <= 0) return false;
        if (matrix_[a * cap_ + b] > 0) {                       // road exists: update weight
            setWeight(a, b, w);
            setWeight(b, a, w);
        } else {
            Edge ea = {b, w}, eb = {a, w};
            adj_[a]->pushBack(ea);
            adj_[b]->pushBack(eb);
            ++edges_;
        }
        matrix_[a * cap_ + b] = w;
        matrix_[b * cap_ + a] = w;
        return true;
    }
    bool addRoad(const std::string& a, const std::string& b, int w) {
        return addRoad(indexOf(a), indexOf(b), w);
    }
    int indexOf(const std::string& name) const {               // O(V)
        for (int i = 0; i < n_; ++i)
            if (names_[i] == name) return i;
        return -1;
    }
    const std::string& name(int i) const { return names_[i]; }
    const SinglyLinkedList<Edge>& neighbors(int i) const { return *adj_[i]; }
    int weight(int a, int b) const { return matrix_[a * cap_ + b]; }
    int vertexCount() const { return n_; }
    int edgeCount() const { return edges_; }

    void displayList() const {
        std::cout << "\n--- Adjacency List ---\n";
        for (int i = 0; i < n_; ++i) {
            std::cout << std::left << std::setw(18) << names_[i] << "-> ";
            bool first = true;
            for (auto* c = adj_[i]->head(); c; c = c->next) {
                if (!first) std::cout << ", ";
                std::cout << names_[c->data.to] << " (" << c->data.weight << ")";
                first = false;
            }
            if (first) std::cout << "(no roads)";
            std::cout << "\n";
        }
    }
    void displayMatrix() const {
        std::cout << "\n--- Adjacency Matrix ---\n";
        std::cout << std::setw(5) << " ";
        for (int j = 0; j < n_; ++j) std::cout << std::setw(5) << j;
        std::cout << "\n";
        for (int i = 0; i < n_; ++i) {
            std::cout << std::setw(5) << i;
            for (int j = 0; j < n_; ++j) std::cout << std::setw(5) << matrix_[i * cap_ + j];
            std::cout << "   <- " << names_[i] << "\n";
        }
    }

private:
    int n_;
    int cap_;
    int edges_;
    std::string* names_;
    SinglyLinkedList<Edge>** adj_;
    int* matrix_;

    void setWeight(int from, int to, int w) {
        for (auto* c = adj_[from]->head(); c; c = c->next)
            if (c->data.to == to) { c->data.weight = w; return; }
    }
    void grow(int newCap) {
        std::string* nn = new std::string[newCap];
        SinglyLinkedList<Edge>** na = new SinglyLinkedList<Edge>*[newCap];
        int* nm = new int[newCap * newCap];
        for (int i = 0; i < newCap * newCap; ++i) nm[i] = 0;
        for (int i = 0; i < newCap; ++i) na[i] = nullptr;
        for (int i = 0; i < n_; ++i) {
            nn[i] = names_[i];
            na[i] = adj_[i];
            for (int j = 0; j < n_; ++j) nm[i * newCap + j] = matrix_[i * cap_ + j];
        }
        delete[] names_;
        delete[] adj_;
        delete[] matrix_;
        names_ = nn;
        adj_ = na;
        matrix_ = nm;
        cap_ = newCap;
    }
};
