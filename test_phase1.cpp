#include <cassert>
#include <iostream>
#include <string>
#include "Models.h"
#include "SinglyLinkedList.h"
#include "DoublyLinkedList.h"
#include "Stack.h"
#include "Queue.h"
#include "PriorityHeap.h"
#include "HashTable.h"

int main() {
    // Singly linked list
    SinglyLinkedList<int> sl;
    sl.pushBack(1); sl.pushBack(2); sl.pushFront(0);
    assert(sl.size() == 3 && sl.contains(2));
    assert(sl.remove(1) && !sl.contains(1) && sl.size() == 2);
    int v; assert(sl.popFront(v) && v == 0);

    // Doubly linked list
    DoublyLinkedList<int> dl;
    dl.pushBack(1); dl.pushBack(2); dl.pushBack(3);
    assert(dl.popBack(v) && v == 3);
    assert(dl.popFront(v) && v == 1 && dl.size() == 1);

    // Stack (LIFO)
    Stack<int> st;
    st.push(1); st.push(2); st.push(3);
    assert(st.pop(v) && v == 3 && st.pop(v) && v == 2);
    assert(st.pop(v) && !st.pop(v));

    // Queue (FIFO)
    Queue<int> q;
    q.enqueue(1); q.enqueue(2); q.enqueue(3);
    assert(q.dequeue(v) && v == 1 && q.dequeue(v) && v == 2);
    assert(q.dequeue(v) && v == 3 && !q.dequeue(v));

    // Heap: priority first, then arrival order
    PriorityHeap<std::string> h;
    h.insert("low-a", 1);
    h.insert("high-a", 5);
    h.insert("mid", 3);
    h.insert("high-b", 5);
    h.insert("low-b", 1);
    std::string s;
    std::string expected[] = {"high-a", "high-b", "mid", "low-a", "low-b"};
    for (int i = 0; i < 5; ++i) { assert(h.extractMax(s) && s == expected[i]); }
    assert(h.empty());

    // Hash table with probing, rehash, delete
    HashTable<Parcel*> ht(8);
    Parcel* ps[100];
    for (int i = 0; i < 100; ++i) {
        ps[i] = new Parcel("TRK" + std::to_string(1000 + i), i, "Warehouse", "Airport", 1.5, i % 5);
        assert(ht.insert(ps[i]->trackingId, ps[i]));
    }
    assert(!ht.insert("TRK1000", ps[0]));            // duplicate rejected
    assert(ht.size() == 100);
    for (int i = 0; i < 100; ++i) {
        Parcel** r = ht.find("TRK" + std::to_string(1000 + i));
        assert(r && (*r)->customerId == i);
    }
    assert(ht.find("NOPE") == nullptr);
    assert(ht.remove("TRK1050") && ht.find("TRK1050") == nullptr);
    assert(ht.find("TRK1051") != nullptr);           // probe chain survives tombstone
    assert(ht.insert("TRK1050", ps[50]));            // tombstone reuse
    for (int i = 0; i < 100; ++i) delete ps[i];

    std::cout << "Phase 1: all tests passed\n";
    return 0;
}
