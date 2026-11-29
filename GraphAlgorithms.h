#pragma once
#include "Graph.h"
#include "Queue.h"
#include "Stack.h"
#include "PriorityHeap.h"
// BFS, DFS, reachability, Dijkstra shortest path, Kruskal MST.
// All built on the project's own Queue, Stack and PriorityHeap (no STL containers).

// ---------- BFS: O(V + E). order[] must hold at least vertexCount() ints ----------
inline int bfs(const Graph& g, int start, int* order) {
    int n = g.vertexCount();
    bool* vis = new bool[n];
    for (int i = 0; i < n; ++i) vis[i] = false;
    Queue<int> q;
    q.enqueue(start);
    vis[start] = true;
    int cnt = 0, u;
    while (q.dequeue(u)) {
        order[cnt++] = u;
        for (auto* c = g.neighbors(u).head(); c; c = c->next) {
            int v = c->data.to;
            if (!vis[v]) { vis[v] = true; q.enqueue(v); }
        }
    }
    delete[] vis;
    return cnt;
}

// ---------- DFS (iterative, custom Stack): O(V + E). Visits neighbours in insertion order ----------
inline int dfs(const Graph& g, int start, int* order) {
    int n = g.vertexCount();
    bool* vis = new bool[n];
    for (int i = 0; i < n; ++i) vis[i] = false;
    Stack<int> st;
    st.push(start);
    int cnt = 0, u;
    while (st.pop(u)) {
        if (vis[u]) continue;
        vis[u] = true;
        order[cnt++] = u;
        int deg = g.neighbors(u).size();
        int* tmp = new int[deg > 0 ? deg : 1];
        int k = 0;
        for (auto* c = g.neighbors(u).head(); c; c = c->next) tmp[k++] = c->data.to;
        for (k = deg - 1; k >= 0; --k)                 // push reversed so first neighbour pops first
            if (!vis[tmp[k]]) st.push(tmp[k]);
        delete[] tmp;
    }
    delete[] vis;
    return cnt;
}

// ---------- Reachability via BFS ----------
inline bool isReachable(const Graph& g, int src, int dst) {
    int n = g.vertexCount();
    int* order = new int[n];
    int cnt = bfs(g, src, order);
    bool found = false;
    for (int i = 0; i < cnt; ++i)
        if (order[i] == dst) { found = true; break; }
    delete[] order;
    return found;
}

// ---------- Dijkstra with custom heap: O((V + E) log V) ----------
struct DistNode {
    int v;
    int d;
    DistNode() : v(0), d(0) {}
    DistNode(int vv, int dd) : v(vv), d(dd) {}
};

// Returns total distance, or -1 if dst is unreachable.
// path[] (size >= vertexCount()) receives vertex indices src..dst; pathLen its length.
inline int shortestPath(const Graph& g, int src, int dst, int* path, int& pathLen) {
    const int INF = 1000000000;
    int n = g.vertexCount();
    int* dist = new int[n];
    int* prev = new int[n];
    bool* done = new bool[n];
    for (int i = 0; i < n; ++i) { dist[i] = INF; prev[i] = -1; done[i] = false; }
    PriorityHeap<DistNode> pq;                          // max-heap; use -distance as priority
    dist[src] = 0;
    pq.insert(DistNode(src, 0), 0);
    DistNode cur;
    while (pq.extractMax(cur)) {
        int u = cur.v;
        if (done[u]) continue;                          // stale entry (lazy deletion)
        done[u] = true;
        if (u == dst) break;
        for (auto* c = g.neighbors(u).head(); c; c = c->next) {
            int v = c->data.to, nd = dist[u] + c->data.weight;
            if (nd < dist[v]) {
                dist[v] = nd;
                prev[v] = u;
                pq.insert(DistNode(v, nd), -nd);
            }
        }
    }
    int result = -1;
    pathLen = 0;
    if (dist[dst] < INF) {
        result = dist[dst];
        int len = 0;
        for (int v = dst; v != -1; v = prev[v]) path[len++] = v;
        for (int i = 0, j = len - 1; i < j; ++i, --j) { int t = path[i]; path[i] = path[j]; path[j] = t; }
        pathLen = len;
    }
    delete[] dist;
    delete[] prev;
    delete[] done;
    return result;
}

// ---------- Kruskal MST: O(E log E) ----------
struct MSTEdge {
    int u, v, w;
};

inline void mergeSortEdges(MSTEdge* a, MSTEdge* tmp, int lo, int hi) {   // [lo, hi)
    if (hi - lo < 2) return;
    int mid = (lo + hi) / 2;
    mergeSortEdges(a, tmp, lo, mid);
    mergeSortEdges(a, tmp, mid, hi);
    int i = lo, j = mid, k = lo;
    while (i < mid && j < hi) tmp[k++] = (a[j].w < a[i].w) ? a[j++] : a[i++];
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi) tmp[k++] = a[j++];
    for (k = lo; k < hi; ++k) a[k] = tmp[k];
}

inline int dsuFind(int* parent, int x) {
    while (parent[x] != x) { parent[x] = parent[parent[x]]; x = parent[x]; }
    return x;
}

// out[] must hold at least max(1, vertexCount()-1) edges. count = edges chosen.
// Returns total cost. If the network is disconnected the result is a spanning forest
// (count < vertexCount()-1).
inline int kruskal(const Graph& g, MSTEdge* out, int& count) {
    int n = g.vertexCount(), m = g.edgeCount();
    count = 0;
    if (n == 0) return 0;
    MSTEdge* all = new MSTEdge[m > 0 ? m : 1];
    MSTEdge* tmp = new MSTEdge[m > 0 ? m : 1];
    int e = 0;
    for (int u = 0; u < n; ++u)
        for (auto* c = g.neighbors(u).head(); c; c = c->next)
            if (u < c->data.to) { all[e].u = u; all[e].v = c->data.to; all[e].w = c->data.weight; ++e; }
    mergeSortEdges(all, tmp, 0, e);
    int* parent = new int[n];
    for (int i = 0; i < n; ++i) parent[i] = i;
    int total = 0;
    for (int i = 0; i < e && count < n - 1; ++i) {
        int a = dsuFind(parent, all[i].u), b = dsuFind(parent, all[i].v);
        if (a != b) {
            parent[a] = b;
            out[count++] = all[i];
            total += all[i].w;
        }
    }
    delete[] all;
    delete[] tmp;
    delete[] parent;
    return total;
}
