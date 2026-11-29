# RouteWise - Smart Delivery and Route Optimization System
**CL2001 - Data Structures Lab: Semester Project Report**
National University of Computer and Emerging Sciences

Team: Zaryab Ahsan 25F-3093, Omar Usman 25F-3101, Waheed Jawwad 25F-3030
Date: 29 November 2026

---

## 1. Problem statement

A courier company delivers parcels across a city. Manual handling makes it hard to prioritise urgent
parcels, find parcel records quickly, undo mistakes, check whether destinations are reachable, and pick
efficient routes. RouteWise is a single console application that solves these problems, using only
data structures implemented by the team (no STL containers).

## 2. Objectives

1. Use pointers and dynamic memory in a large C++ program, releasing all memory correctly.
2. Build linked lists, a stack, a queue, a heap, a hash table, BST, AVL tree and graph from scratch.
3. Integrate them so each one solves a real problem in the application.
4. Implement BFS, DFS, shortest path and minimum spanning tree.
5. Test, document and publish the project professionally.

## 3. System design

The application class `RouteWise` (RouteWise.h) owns every structure. A single owner list holds the
`Parcel` objects, and other structures keep pointers to them.

| Requirement | Structure used | Why it fits |
|-------------|----------------|-------------|
| Customer records | Singly linked list | Simple growing collection, O(1) append |
| Fast tracking lookup | Hash table, linear probing, tombstones, rehash at load 0.6 | Average O(1) search by tracking ID |
| Ordered parcel index | BST and AVL tree | Sorted display and predictable search |
| Normal deliveries | Queue | Strict arrival order |
| Urgent deliveries | Binary max-heap | Highest priority first, ties by arrival |
| Delivery history | Doubly linked list | O(1) add at the end, O(1) removal for undo, newest-first display |
| Undo | Stack | Last operation reversed first |
| City network | Graph: adjacency list + adjacency matrix | Lists for traversal, matrix for O(1) road lookup |
| Network exploration | BFS (queue), DFS (stack) | Traversal order and reachability |
| Best route | Dijkstra with the custom heap | Non-negative road weights |
| Network planning | Kruskal MST (merge sort + union-find) | Minimum total road cost |

### 3.1 Dispatch and undo

`Process Next Delivery` takes the highest-priority urgent parcel (equal priority: earliest arrival). If
no urgent parcel exists it takes the front of the normal queue. The parcel becomes *In Transit*, a
history entry is added, and an undo record (parcel, previous status, action) is pushed on the stack.
`Mark as Delivered` works the same way for In Transit parcels. `Undo` pops the stack, restores the
status, removes the history entry, and for a dispatch puts the parcel back at its original place: the
heap insert accepts the original arrival number, and the queue has an `enqueueFront` operation.

### 3.2 Graph and algorithms

Roads are undirected with positive integer weights (km). Adding an existing road updates its weight.
- **BFS** uses the custom queue, **DFS** uses the custom stack (neighbours visited in insertion order).
- **Dijkstra** uses the custom max-heap with negated distance as priority and lazy deletion of stale entries.
- **Kruskal** collects each road once, merge-sorts by weight, and joins components with union-find
  (path compression). A disconnected network produces a spanning forest, and the program says so.

### 3.3 Memory management

All `new` allocations have a matching `delete`: list nodes, tree nodes, heap/graph/hash arrays, and
parcels (freed by the owner list in the `RouteWise` destructor). Copying is disabled on every structure to
prevent double frees. Valgrind (`--leak-check=full`) reports no errors or leaks for the unit tests and for
the full scripted demo.

## 4. Time complexity analysis

n = parcels, V = locations, E = roads, u = urgent parcels pending.

| Operation | Time | Reasoning |
|-----------|------|-----------|
| List push/pop at ends | O(1) | Head and tail pointers kept |
| Stack, queue operations | O(1) | Linked nodes, front/rear/top pointers |
| Heap insert, extract-max | O(log n) | Sift up/down along tree height |
| Hash insert/find/remove | O(1) avg, O(n) worst | Linear probing; load factor kept at or below 0.6; bit-mixed djb2 hash avoids clustering of sequential IDs |
| BST insert/search | O(log n) avg, O(n) worst | Sorted input degenerates into a list |
| AVL insert/search | O(log n) | Height at most about 1.44 log2 n via rotations |
| In-order traversal | O(n) | Visits each node once |
| BFS, DFS | O(V + E) | Each vertex and edge handled once |
| Dijkstra | O((V + E) log V) | Each edge may insert one heap entry |
| Kruskal | O(E log E) | Dominated by sorting edges; union-find is nearly constant |
| Display pending (urgent) | O(u²) | Insertion sort of a temporary copy, so the heap is untouched |
| Process next delivery | O(log n) + Dijkstra | Heap extract plus route display |
| Undo | O(1), O(log n) for heap re-insert | Stack pop plus restore |
| Graph space | O(V² + E) | Adjacency matrix plus lists |

## 5. Testing

- `test_phase1.cpp` checks the list, stack, queue, heap tie-breaking, hash insert/find/delete,
  duplicate rejection, tombstone reuse, and rehashing with 100 records.
- `test_phase2.cpp` checks sorted traversal of both trees, AVL height bound, graph growth, duplicate
  names, road updates, shortest path (Warehouse to Airport = 18 km), unreachable vertices, BFS/DFS order,
  and MST cost.
- A scripted end-to-end run (`demo_input.txt`) covers dispatch order, undo of dispatch and delivery,
  invalid input, case-insensitive locations, and every menu option.
- Bad data files (duplicate IDs, unknown customers, bad weights, malformed lines) are reported and skipped,
  and empty data folders and closed input (EOF) exit cleanly.

### 5.1 BST vs AVL results

| Dataset | BST height | AVL height | AVL rotations |
|---------|-----------|------------|---------------|
| 16 parcels (15 sample + 1 registered in the demo) | 16 | 5 | 11 |
| 1000 ascending keys, search for last key | 1000 (1000 comparisons) | 10 (10 comparisons) | 990 |

Sequential tracking IDs are the worst case for a plain BST, which becomes a linked list, while the AVL
tree keeps logarithmic height.

### 5.2 Sample outputs

- Shortest route Warehouse to Airport: Warehouse -> City Center -> University -> Airport, 18 km.
- Dispatch order for the sample data: TRK1002, TRK1007, TRK1013 (priority 5, by arrival), then TRK1004,
  TRK1010 (priority 4), then normal parcels TRK1001, TRK1003, ... in arrival order.
- Minimum network for the 12-location sample: 11 roads, total cost 63 km.

## 6. Challenges and solutions

| Challenge | Solution |
|-----------|----------|
| Undo must restore the exact queue position | Heap accepts an explicit arrival number; queue gets `enqueueFront` |
| Sequential tracking IDs clustered in the hash table | Added bit mixing to the hash function (missed lookup dropped from 14 probes to 3) |
| Single memory owner for parcels shared by six structures | One owner list; others hold non-owning pointers |
| Callback state lost in tree traversal | Traversal takes the callback by forwarding reference |
| Robust input | Validated readers for numbers, empty fields, unknown locations, and closed input |

## 7. Conclusion

RouteWise integrates all required data structures into one working application in which each
structure solves a clear problem, with tested algorithms, documented complexity, and leak-free memory
management. Possible extensions are file persistence, login roles, and a graphical map.

## 8. Team contributions

| Name | Roll no. | Contribution |
|------|----------|--------------|
| Zaryab Ahsan | 25F-3093 | Shortest Delivery Route & Display city network & Add Urgent Delivery |
| Omar Usman | 25F-3101 | Generate minimum delivery network & Undo Last operation & Search Parcel |
| Waheed Jawwad | 25F-3030 | Disply system statistics & Display Parcel Record & Marked parcel as delivered |
