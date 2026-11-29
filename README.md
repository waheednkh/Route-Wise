# RouteWise - Smart Delivery and Route Optimization System

A console-based C++17 delivery management system built for **CL2001 - Data Structures Lab**
(FAST-NUCES). RouteWise manages customers and parcels, dispatches normal and urgent deliveries,
supports undo, indexes parcels with BST/AVL trees and a hash table, and models a city road network
to compute traversals, shortest routes and a minimum-cost network.

**Every required data structure is implemented from scratch.** No STL containers
(`vector`, `list`, `map`, `stack`, `queue`, `priority_queue`, ...) are used. Only `std::string`,
`iostream`, `fstream` and formatting utilities are used.

## Features

| Menu | Feature | Structure / algorithm |
|------|---------|-----------------------|
| 1 | Register customer | Singly linked list |
| 2 | Register parcel (validated, auto tracking ID) | Dynamic memory + hash table + BST + AVL |
| 3 | Search parcel by tracking ID (reports probe count) | Hash table, linear probing |
| 4 | Add normal delivery request | Queue (FIFO) |
| 5 | Add urgent delivery request | Max-heap (priority, then arrival order) |
| 6 | Process next delivery (urgent first, then normal) + recommended route | Heap, queue, Dijkstra |
| 7 | Mark parcel as delivered | Hash lookup, doubly linked list (history) |
| 8 | Undo last dispatch/delivery | Stack |
| 9 | Display pending deliveries in dispatch order | Heap + queue |
| 10 | Parcel records (AVL order, BST order), delivery history, customers | AVL, BST, doubly linked list |
| 11 | City network: display, add location, add road | Graph (adjacency list + adjacency matrix) |
| 12 / 13 | BFS / DFS traversal + reachability check | Queue / Stack |
| 14 | Shortest delivery route | Dijkstra with custom heap |
| 15 | Minimum delivery network | Kruskal MST (merge sort + union-find) |
| 16 | Compare BST vs AVL height and search cost | BST, AVL |
| 17 | System statistics | All |
| 18 | Exit (all memory freed) | - |

## Project structure

```
RouteWise/
  main.cpp               menu loop (18 options)
  RouteWise.h            integrated application class
  Models.h               Customer, Parcel, ParcelStatus
  SinglyLinkedList.h     custom singly linked list
  DoublyLinkedList.h     custom doubly linked list (delivery history)
  Stack.h                custom stack (undo)
  Queue.h                custom queue (normal deliveries, BFS)
  PriorityHeap.h         custom max-heap (urgent deliveries, Dijkstra)
  HashTable.h            open-addressing hash table, linear probing
  BST.h / AVLTree.h      ordered parcel indexes
  Graph.h                adjacency list + adjacency matrix
  GraphAlgorithms.h      BFS, DFS, reachability, Dijkstra, Kruskal
  Utils.h                input validation and string helpers
  test_phase1.cpp        unit tests: lists, stack, queue, heap, hash table
  test_phase2.cpp        unit tests: BST, AVL, graph, algorithms
  network.txt customers.txt parcels.txt   sample dataset
  demo_input.txt         scripted run of the required demo scenario
  Makefile
```

## Build and run

Requires `g++` with C++17 support (Linux, macOS, or Windows with MinGW/WSL).

```bash
make            # builds routewise, test_phase1, test_phase2
make test       # runs the unit tests
./routewise     # run, loading the sample data from the current folder
./routewise path/to/data    # load network.txt, customers.txt, parcels.txt from another folder
./routewise < demo_input.txt   # replay the scripted demo
```

Without make: `g++ -std=c++17 -Wall -Wextra main.cpp -o routewise`

## Data file formats

The program is not hard-coded to the demo data. It loads any files in these formats, and everything
can also be entered through the menu. Lines starting with `#` are comments; bad lines are reported and skipped.

```
network.txt     L|Warehouse                       (location)
                R|Warehouse|City Center|5         (two-way road, km)
customers.txt   id|name|phone|address
parcels.txt     trackingId|customerId|source|destination|weightKg|priority(1-5)|request (N / U / -)
```

## Design decisions

- **Dispatch rule:** urgent parcels are always dispatched before normal ones. Inside the heap, higher
  priority (1-5) goes first and equal priorities go in arrival order (FIFO). Normal parcels go in arrival order.
- **Undo scope:** undo reverses the most recent *dispatch* or *delivery*. Undoing a dispatch puts the
  parcel back at its original place (queue front, or heap with its original arrival number) and removes
  its history entry. Undoing a delivery sets the parcel back to In Transit.
- **Ownership:** one list owns every `Parcel`; the hash table, BST, AVL, queue and heap only hold pointers,
  so memory is freed exactly once.
- **Locations** are matched case-insensitively ("city center" works).

## Time complexity (n = parcels, V = locations, E = roads)

| Operation | Complexity |
|-----------|------------|
| Linked list push / pop front or back | O(1) |
| Stack push / pop, Queue enqueue / dequeue | O(1) |
| Heap insert / extract-max | O(log n) |
| Hash table insert / find / remove (linear probing) | O(1) average, O(n) worst; rehash is amortised O(1) |
| BST insert / search | O(log n) average, O(n) worst (sorted input) |
| AVL insert / search | O(log n) worst case |
| In-order traversal (sorted display) | O(n) |
| Add location / add road | O(V) name check / O(1) (amortised growth) |
| BFS, DFS | O(V + E) |
| Dijkstra (lazy-deletion heap) | O((V + E) log V) |
| Kruskal MST | O(E log E) |
| Display pending (urgent sorted copy) | O(u²) for u urgent parcels (insertion sort of a copy) |
| Space: graph | O(V² + E) (matrix + lists) |

BST vs AVL (menu 16): inserting 1000 ascending keys gives a BST of height 1000 (search = 1000
comparisons) but an AVL tree of height 10 (10 comparisons, 990 rotations).

## Screenshots

Add screenshots to a `screenshots/` folder and link them here (see GITHUB_GUIDE.md):
parcel registration, priority dispatching, tracking lookup, route optimization, BST vs AVL, MST.

## Team

| Name | Roll no. | Contribution |
|------|----------|--------------|
| Zaryab Ahsan | 25F-3093 | Shortest Delivery Route & Display city network & Add Urgent Delivery |
| Omar Usman | 25F-3101 | Generate minimum delivery network & Undo Last operation & Search Parcel |
| Waheed Jawwad | 25F-3030 | Disply system statistics & Display Parcel Record & Marked parcel as delivered |
