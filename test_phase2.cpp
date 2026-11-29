#include <cassert>
#include <iostream>
#include <string>
#include "BST.h"
#include "AVLTree.h"
#include "Graph.h"
#include "GraphAlgorithms.h"

struct Collector {
    std::string prev;
    bool sorted;
    int n;
    Collector() : sorted(true), n(0) {}
    void operator()(const std::string& k, int) {
        if (n > 0 && !(prev < k)) sorted = false;
        prev = k;
        ++n;
    }
};

static std::string key(int i) {
    std::string s = std::to_string(i);
    while (s.size() < 5) s = "0" + s;
    return "TRK" + s;
}

int main() {
    // ---- BST vs AVL on sorted (worst-case) data ----
    BST<int> bst;
    AVLTree<int> avl;
    const int N = 1000;
    for (int i = 0; i < N; ++i) {
        assert(bst.insert(key(i), i));
        assert(avl.insert(key(i), i));
    }
    assert(!bst.insert(key(5), 5) && !avl.insert(key(5), 5));   // duplicates rejected
    assert(bst.size() == N && avl.size() == N);
    assert(bst.height() == N);                                  // degenerates to a list
    assert(avl.height() <= 14);                                 // ~1.44 * log2(1000)
    assert(avl.rotations() > 0);
    Collector cb, ca;
    bst.inorder(cb);
    avl.inorder(ca);
    assert(cb.sorted && ca.sorted && cb.n == N && ca.n == N);
    int* r = bst.search(key(999));
    assert(r && *r == 999);
    int bstCmp = bst.lastComparisons();
    r = avl.search(key(999));
    assert(r && *r == 999);
    assert(avl.lastComparisons() < bstCmp);
    assert(avl.search("NOPE") == nullptr && bst.search("NOPE") == nullptr);

    // ---- Graph: sample city network ----
    Graph g;
    const char* names[] = {"Warehouse", "City Center", "University", "Hospital",
                           "Airport", "Railway Station", "Industrial Area", "Residential Area"};
    for (int i = 0; i < 8; ++i) assert(g.addLocation(names[i]) == i);
    assert(g.addLocation("Airport") == -1);                      // duplicate name
    assert(g.addRoad("Warehouse", "City Center", 5));
    assert(g.addRoad("City Center", "University", 6));
    assert(g.addRoad("University", "Airport", 7));
    assert(g.addRoad("Warehouse", "Airport", 25));
    assert(g.addRoad("City Center", "Hospital", 4));
    assert(g.addRoad("Hospital", "University", 9));
    assert(g.addRoad("Railway Station", "Airport", 3));
    assert(g.addRoad("Industrial Area", "Warehouse", 8));
    assert(g.addRoad("Residential Area", "University", 5));
    assert(g.addRoad("Industrial Area", "Residential Area", 12));
    assert(!g.addRoad("Warehouse", "Nowhere", 3));               // unknown location
    assert(!g.addRoad("Warehouse", "Airport", -1));              // bad weight
    assert(g.edgeCount() == 10);
    assert(g.weight(0, 4) == 25 && g.weight(4, 0) == 25);
    assert(g.addRoad("Warehouse", "Airport", 30));               // update, not duplicate
    assert(g.edgeCount() == 10 && g.weight(0, 4) == 30);
    g.addRoad("Warehouse", "Airport", 25);

    // grow beyond initial capacity (8) keeps data intact
    for (int i = 0; i < 20; ++i) assert(g.addLocation("Extra" + std::to_string(i)) >= 0);
    assert(g.vertexCount() == 28 && g.weight(0, 1) == 5 && g.neighbors(0).size() == 3);

    // ---- Shortest path ----
    int path[64], len = 0;
    int d = shortestPath(g, g.indexOf("Warehouse"), g.indexOf("Airport"), path, len);
    assert(d == 18 && len == 4);
    assert(g.name(path[0]) == "Warehouse" && g.name(path[1]) == "City Center");
    assert(g.name(path[2]) == "University" && g.name(path[3]) == "Airport");
    d = shortestPath(g, 0, g.indexOf("Extra3"), path, len);      // isolated vertex
    assert(d == -1 && len == 0);
    d = shortestPath(g, 0, 0, path, len);
    assert(d == 0 && len == 1);

    // ---- Reachability ----
    assert(isReachable(g, 0, g.indexOf("Railway Station")));
    assert(!isReachable(g, 0, g.indexOf("Extra0")));

    // ---- MST (Kruskal): 3+4+5+5+6+7+8 = 38 over the 8 connected locations ----
    MSTEdge mst[64];
    int cnt = 0;
    int total = kruskal(g, mst, cnt);
    assert(total == 38 && cnt == 7);                             // forest: extras are isolated

    // ---- BFS / DFS order on a small known graph ----
    Graph s;
    for (int i = 0; i < 4; ++i) s.addLocation(std::to_string(i));
    s.addRoad(0, 1, 1); s.addRoad(0, 2, 1); s.addRoad(1, 3, 1); s.addRoad(2, 3, 1);
    int ord[4];
    assert(bfs(s, 0, ord) == 4 && ord[0] == 0 && ord[1] == 1 && ord[2] == 2 && ord[3] == 3);
    assert(dfs(s, 0, ord) == 4 && ord[0] == 0 && ord[1] == 1 && ord[2] == 3 && ord[3] == 2);

    // BFS/DFS on the big graph only reach the connected component (8 vertices)
    int big[64];
    assert(bfs(g, 0, big) == 8 && dfs(g, 0, big) == 8);

    std::cout << "Phase 2: all tests passed\n";
    return 0;
}
