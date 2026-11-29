#pragma once
#include <iostream>
#include <iomanip>
#include <fstream>
#include <cstdio>
#include <string>
#include "Models.h"
#include "SinglyLinkedList.h"
#include "DoublyLinkedList.h"
#include "Stack.h"
#include "Queue.h"
#include "PriorityHeap.h"
#include "HashTable.h"
#include "BST.h"
#include "AVLTree.h"
#include "Graph.h"
#include "GraphAlgorithms.h"
#include "Utils.h"

// One undoable status-changing operation.
struct UndoRecord {
    Parcel* parcel;
    ParcelStatus prevStatus;
    int action;                 // 0 = dispatched (processed), 1 = delivered
    UndoRecord() : parcel(nullptr), prevStatus(ParcelStatus::REGISTERED), action(0) {}
};

// One line of delivery history.
struct HistoryEntry {
    std::string trackingId;
    std::string event;          // "Dispatched" or "Delivered"
    std::string destination;
};

// The integrated application: every required structure is used here.
//  Customers ............ SinglyLinkedList<Customer>
//  Parcel lookup ........ HashTable<Parcel*> (linear probing)
//  Ordered parcel index . BST<Parcel*> and AVLTree<Parcel*>
//  Normal requests ...... Queue<Parcel*>
//  Urgent requests ...... PriorityHeap<Parcel*>
//  Delivery history ..... DoublyLinkedList<HistoryEntry>
//  Undo ................. Stack<UndoRecord>
//  City network ......... Graph (adjacency list + matrix) + BFS/DFS/Dijkstra/Kruskal
class RouteWise {
public:
    RouteWise() : arrivalCounter_(0), nextAutoId_(1001), deliveredCount_(0) {}
    ~RouteWise() {
        // allParcels_ is the single owner of every Parcel; all other structures hold aliases.
        for (auto* c = allParcels_.head(); c; c = c->next) delete c->data;
    }
    RouteWise(const RouteWise&) = delete;
    RouteWise& operator=(const RouteWise&) = delete;

    // ===================== Data loading =====================
    // Reads network.txt, customers.txt, parcels.txt from dir (missing files are skipped).
    void loadData(const std::string& dir) {
        std::string base = (dir.empty() || dir == ".") ? "" : dir + "/";
        int l = 0, r = 0, c = 0, p = 0;
        loadNetwork(base + "network.txt", l, r);
        loadCustomers(base + "customers.txt", c);
        loadParcels(base + "parcels.txt", p);
        std::cout << "Loaded: " << l << " locations, " << r << " roads, " << c << " customers, "
                  << p << " parcels.\n";
    }

    // ===================== Module 1: customers and parcels =====================
    void registerCustomer() {
        std::cout << "\n--- Register Customer ---\n";
        int id = util::readInt("Customer ID (positive number): ", 1, 1000000000);
        if (util::eofFlag()) return;
        if (findCustomer(id)) { std::cout << "A customer with ID " << id << " already exists.\n"; return; }
        std::string name = util::readNonEmpty("Name: ");
        std::string phone = util::readNonEmpty("Phone: ");
        std::string addr = util::readNonEmpty("Address: ");
        if (util::eofFlag()) return;
        customers_.pushBack(Customer(id, name, phone, addr));
        std::cout << "Customer registered: " << name << " (ID " << id << ")\n";
    }

    void registerParcel() {
        std::cout << "\n--- Register Parcel ---\n";
        if (graph_.vertexCount() < 2) { std::cout << "Add at least two locations first (option 11).\n"; return; }
        if (customers_.empty()) { std::cout << "Register a customer first (option 1).\n"; return; }
        int cust = util::readInt("Customer ID: ", 1, 1000000000);
        if (util::eofFlag()) return;
        if (!findCustomer(cust)) { std::cout << "No customer with ID " << cust << ".\n"; return; }
        std::string trk = util::readLine("Tracking ID (blank = auto-generate): ");
        printLocationNames();
        std::string src = util::readLine("Source location (blank = Warehouse): ");
        if (src.empty()) src = "Warehouse";
        std::string dst = util::readNonEmpty("Destination location: ");
        double w = util::readDouble("Weight in kg: ", 0.01, 100000.0);
        int pri = util::readInt("Priority (1 = lowest ... 5 = highest): ", 1, 5);
        if (util::eofFlag()) return;
        std::string err;
        Parcel* p = createParcel(trk, cust, src, dst, w, pri, err);
        if (!p) { std::cout << "Could not register parcel: " << err << "\n"; return; }
        std::cout << "Parcel registered. Tracking ID: " << p->trackingId << "\n";
        int req = util::readInt("Request delivery now? 1) Normal  2) Urgent  3) Later : ", 1, 3);
        if (util::eofFlag()) return;
        if (req == 1) queueParcel(p, false);
        else if (req == 2) queueParcel(p, true);
    }

    void searchParcel() {
        std::cout << "\n--- Search Parcel (hash table, tracking ID) ---\n";
        std::string trk = util::readNonEmpty("Tracking ID: ");
        if (util::eofFlag()) return;
        Parcel** r = parcelTable_.find(trk);
        int probes = parcelTable_.lastProbeCount();
        if (!r) {
            std::cout << "No parcel found with tracking ID '" << trk << "' (" << probes << " probe(s)).\n";
            return;
        }
        Parcel* p = *r;
        Customer* c = findCustomer(p->customerId);
        std::cout << "Found in " << probes << " probe(s).\n";
        std::cout << "  Tracking ID : " << p->trackingId << "\n"
                  << "  Customer    : " << (c ? c->name : "?") << " (ID " << p->customerId << ")\n"
                  << "  Route       : " << p->source << " -> " << p->destination << "\n"
                  << "  Weight      : " << fmtWeight(p->weight) << " kg\n"
                  << "  Priority    : " << p->priority << (p->urgent ? " (urgent request)" : "") << "\n"
                  << "  Status      : " << statusToString(p->status) << "\n";
    }

    // ===================== Module 2: dispatch =====================
    void addRequest(bool urgent) {
        std::cout << (urgent ? "\n--- Add Urgent Delivery Request ---\n" : "\n--- Add Normal Delivery Request ---\n");
        std::string trk = util::readNonEmpty("Tracking ID of registered parcel: ");
        if (util::eofFlag()) return;
        Parcel** r = parcelTable_.find(trk);
        if (!r) { std::cout << "No parcel found with tracking ID '" << trk << "'.\n"; return; }
        if ((*r)->status != ParcelStatus::REGISTERED) {
            std::cout << "Parcel is already " << statusToString((*r)->status) << "; it cannot be requested again.\n";
            return;
        }
        queueParcel(*r, urgent);
    }

    // Urgent heap first (highest priority, then earliest arrival), otherwise normal queue (FIFO).
    void processNext() {
        std::cout << "\n--- Process Next Delivery ---\n";
        Parcel* p = nullptr;
        bool fromUrgent = false;
        if (urgent_.extractMax(p)) fromUrgent = true;
        else if (!normal_.dequeue(p)) { std::cout << "No pending deliveries.\n"; return; }

        UndoRecord rec;
        rec.parcel = p;
        rec.prevStatus = p->status;
        rec.action = 0;
        p->status = ParcelStatus::IN_TRANSIT;
        undo_.push(rec);
        HistoryEntry h = {p->trackingId, "Dispatched", p->destination};
        history_.pushBack(h);

        std::cout << "Dispatched " << p->trackingId << " (" << (fromUrgent ? "URGENT" : "normal")
                  << ", priority " << p->priority << ") " << p->source << " -> " << p->destination << "\n";
        printRoute(graph_.indexOf(p->source), graph_.indexOf(p->destination));
    }

    void markDelivered() {
        std::cout << "\n--- Mark Parcel as Delivered ---\n";
        std::string trk = util::readNonEmpty("Tracking ID: ");
        if (util::eofFlag()) return;
        Parcel** r = parcelTable_.find(trk);
        if (!r) { std::cout << "No parcel found with tracking ID '" << trk << "'.\n"; return; }
        Parcel* p = *r;
        if (p->status != ParcelStatus::IN_TRANSIT) {
            std::cout << "Only parcels that are In Transit can be delivered (this one is "
                      << statusToString(p->status) << ").\n";
            return;
        }
        UndoRecord rec;
        rec.parcel = p;
        rec.prevStatus = p->status;
        rec.action = 1;
        p->status = ParcelStatus::DELIVERED;
        undo_.push(rec);
        HistoryEntry h = {p->trackingId, "Delivered", p->destination};
        history_.pushBack(h);
        ++deliveredCount_;
        std::cout << "Parcel " << p->trackingId << " marked as delivered to " << p->destination << ".\n";
    }

    // ===================== Module 3: undo =====================
    void undoLast() {
        std::cout << "\n--- Undo Last Operation ---\n";
        UndoRecord rec;
        if (!undo_.pop(rec)) { std::cout << "Nothing to undo.\n"; return; }
        HistoryEntry h;
        history_.popBack(h);                                   // matching history entry
        Parcel* p = rec.parcel;
        p->status = rec.prevStatus;
        if (rec.action == 0) {                                 // undo dispatch: back into its queue
            if (p->urgent) urgent_.insert(p, p->priority, p->arrival);
            else normal_.enqueueFront(p);
            std::cout << "Undid dispatch of " << p->trackingId << "; it is " << statusToString(p->status)
                      << " again at its original place in the "
                      << (p->urgent ? "urgent heap" : "normal queue") << ".\n";
        } else {                                               // undo delivery
            if (deliveredCount_ > 0) --deliveredCount_;
            std::cout << "Undid delivery of " << p->trackingId << "; it is " << statusToString(p->status)
                      << " again.\n";
        }
    }

    void displayPending() {
        std::cout << "\n--- Pending Deliveries ---\n";
        int n = urgent_.size();
        std::cout << "Urgent (dispatch order: priority, then arrival): " << n << "\n";
        if (n > 0) {
            Parcel** arr = new Parcel*[n];
            int k = 0;
            urgent_.forEach([&](Parcel* p, int) { arr[k++] = p; });
            for (int i = 1; i < n; ++i) {                      // insertion sort: best first
                Parcel* key = arr[i];
                int j = i - 1;
                while (j >= 0 && better(key, arr[j])) { arr[j + 1] = arr[j]; --j; }
                arr[j + 1] = key;
            }
            printParcelHeader();
            for (int i = 0; i < n; ++i) printParcelRow(arr[i]);
            delete[] arr;
        }
        std::cout << "\nNormal (FIFO order): " << normal_.size() << "\n";
        if (!normal_.empty()) {
            printParcelHeader();
            normal_.forEach([&](Parcel* p) { printParcelRow(p); });
        }
        if (urgent_.empty() && normal_.empty()) std::cout << "(nothing pending)\n";
    }

    // ===================== Records, history, customers =====================
    void displayRecords() {
        std::cout << "\n--- Records ---\n"
                  << "1) Parcels in sorted order (AVL index)\n"
                  << "2) Parcels in sorted order (BST index)\n"
                  << "3) Delivery history (newest first)\n"
                  << "4) Customers\n";
        int c = util::readInt("Choice: ", 1, 4);
        if (util::eofFlag()) return;
        if (c == 1 || c == 2) {
            if (allParcels_.empty()) { std::cout << "No parcels registered.\n"; return; }
            printParcelHeader();
            if (c == 1) avl_.inorder([&](const std::string&, Parcel* p) { printParcelRow(p); });
            else bst_.inorder([&](const std::string&, Parcel* p) { printParcelRow(p); });
            std::cout << allParcels_.size() << " parcel(s).\n";
        } else if (c == 3) {
            if (history_.empty()) { std::cout << "History is empty.\n"; return; }
            std::cout << std::left << std::setw(12) << "Tracking" << std::setw(13) << "Event" << "Destination\n";
            history_.forEachReverse([&](const HistoryEntry& h) {
                std::cout << std::left << std::setw(12) << h.trackingId << std::setw(13) << h.event
                          << h.destination << "\n";
            });
        } else {
            if (customers_.empty()) { std::cout << "No customers registered.\n"; return; }
            std::cout << std::left << std::setw(8) << "ID" << std::setw(20) << "Name" << std::setw(16)
                      << "Phone" << "Address\n";
            customers_.forEach([&](const Customer& cu) {
                std::cout << std::left << std::setw(8) << cu.id << std::setw(20) << util::fit(cu.name, 20)
                          << std::setw(16) << util::fit(cu.phone, 16) << cu.address << "\n";
            });
        }
    }

    // ===================== Modules 5-8: city network =====================
    void networkMenu() {
        for (;;) {
            std::cout << "\n--- City Network ---\n1) Display network (list + matrix)\n2) Add location\n"
                      << "3) Add road\n0) Back\n";
            int c = util::readInt("Choice: ", 0, 3);
            if (util::eofFlag() || c == 0) return;
            if (c == 1) {
                if (graph_.vertexCount() == 0) { std::cout << "The network is empty.\n"; continue; }
                std::cout << graph_.vertexCount() << " location(s), " << graph_.edgeCount() << " road(s).\n";
                graph_.displayList();
                graph_.displayMatrix();
            } else if (c == 2) {
                std::string name = util::readNonEmpty("New location name: ");
                if (util::eofFlag()) return;
                if (name.find('|') != std::string::npos) { std::cout << "Name cannot contain '|'.\n"; continue; }
                if (findLocation(name) >= 0 || graph_.addLocation(name) < 0) std::cout << "That location already exists.\n";
                else std::cout << "Location added: " << name << "\n";
            } else {
                printLocationNames();
                std::string a = util::readNonEmpty("From location: ");
                std::string b = util::readNonEmpty("To location: ");
                int w = util::readInt("Distance/cost (km, positive): ", 1, 1000000);
                if (util::eofFlag()) return;
                int ia = findLocation(a), ib = findLocation(b);
                if (ia < 0 || ib < 0) std::cout << "Unknown location.\n";
                else if (ia == ib) std::cout << "A road must connect two different locations.\n";
                else {
                    bool existed = graph_.weight(ia, ib) > 0;
                    graph_.addRoad(ia, ib, w);
                    std::cout << (existed ? "Road updated: " : "Road added: ") << graph_.name(ia) << " <-> "
                              << graph_.name(ib) << " (" << w << " km)\n";
                }
            }
        }
    }

    void traversal(bool useBfs) {
        std::cout << (useBfs ? "\n--- BFS Traversal ---\n" : "\n--- DFS Traversal ---\n");
        int n = graph_.vertexCount();
        if (n == 0) { std::cout << "The network is empty.\n"; return; }
        printLocationNames();
        std::string s = util::readLine("Start location (blank = Warehouse): ");
        if (util::eofFlag()) return;
        int start = s.empty() ? findLocation("Warehouse") : findLocation(s);
        if (start < 0) {
            if (!s.empty()) { std::cout << "Unknown location '" << s << "'.\n"; return; }
            start = 0;
        }
        int* order = new int[n];
        int cnt = useBfs ? bfs(graph_, start, order) : dfs(graph_, start, order);
        std::cout << "Traversal order from " << graph_.name(start) << ":\n  ";
        for (int i = 0; i < cnt; ++i) std::cout << (i ? " -> " : "") << graph_.name(order[i]);
        std::cout << "\nVisited " << cnt << " of " << n << " location(s).\n";
        if (cnt < n) {
            bool* seen = new bool[n];
            for (int i = 0; i < n; ++i) seen[i] = false;
            for (int i = 0; i < cnt; ++i) seen[order[i]] = true;
            std::cout << "Not reachable: ";
            bool first = true;
            for (int i = 0; i < n; ++i)
                if (!seen[i]) { std::cout << (first ? "" : ", ") << graph_.name(i); first = false; }
            std::cout << "\n";
            delete[] seen;
        }
        delete[] order;
        std::string d = util::readLine("Check reachability of destination (blank = skip): ");
        if (!d.empty()) {
            int di = findLocation(d);
            if (di < 0) std::cout << "Unknown location '" << d << "'.\n";
            else std::cout << graph_.name(di) << (isReachable(graph_, start, di) ? " IS" : " is NOT")
                           << " reachable from " << graph_.name(start) << ".\n";
        }
    }

    void shortestRoute() {
        std::cout << "\n--- Find Shortest Delivery Route ---\n";
        if (graph_.vertexCount() < 2) { std::cout << "The network needs at least two locations.\n"; return; }
        printLocationNames();
        std::string s = util::readLine("Source (blank = Warehouse): ");
        if (s.empty()) s = "Warehouse";
        std::string d = util::readNonEmpty("Destination: ");
        if (util::eofFlag()) return;
        int si = findLocation(s), di = findLocation(d);
        if (si < 0 || di < 0) { std::cout << "Unknown location.\n"; return; }
        std::cout << "Source: " << graph_.name(si) << "\nDestination: " << graph_.name(di) << "\n";
        printRoute(si, di);
    }

    void minimumNetwork() {
        std::cout << "\n--- Minimum Delivery Network (Kruskal MST) ---\n";
        int n = graph_.vertexCount();
        if (n < 2) { std::cout << "The network needs at least two locations.\n"; return; }
        MSTEdge* out = new MSTEdge[n];
        int cnt = 0;
        int total = kruskal(graph_, out, cnt);
        std::cout << "Selected connections:\n";
        for (int i = 0; i < cnt; ++i)
            std::cout << "  " << std::left << std::setw(18) << graph_.name(out[i].u) << " <-> " << std::setw(18)
                      << graph_.name(out[i].v) << std::right << std::setw(4) << out[i].w << " km\n";
        std::cout << std::left << "Total network cost: " << total << " km (" << cnt << " roads)\n";
        if (cnt < n - 1)
            std::cout << "Note: the network is not fully connected, so this is a spanning forest.\n";
        delete[] out;
    }

    // ===================== Module 4: BST vs AVL =====================
    void compareTrees() {
        std::cout << "\n--- Compare BST and AVL ---\n";
        std::cout << "Current parcel dataset (" << bst_.size() << " parcels): BST height = " << bst_.height()
                  << ", AVL height = " << avl_.height() << ", AVL rotations = " << avl_.rotations() << "\n";
        int n = util::readInt("Build a sorted demo dataset of how many keys? (1-5000, 0 = skip): ", 0, 5000);
        if (util::eofFlag() || n == 0) return;
        BST<int> b;
        AVLTree<int> a;
        std::string last;
        for (int i = 1; i <= n; ++i) {                          // ascending keys = worst case for a plain BST
            std::string k = std::to_string(i);
            while (k.size() < 6) k = "0" + k;
            last = "K" + k;
            b.insert(last, i);
            a.insert(last, i);
        }
        b.search(last);
        a.search(last);
        std::cout << "Inserted " << n << " keys in ascending order:\n"
                  << "  BST : height " << b.height() << ", comparisons to find last key = " << b.lastComparisons() << "\n"
                  << "  AVL : height " << a.height() << ", comparisons to find last key = " << a.lastComparisons()
                  << ", rotations = " << a.rotations() << "\n"
                  << "The BST degenerates into a linked list (O(n)); the AVL tree stays balanced (O(log n)).\n";
    }

    // ===================== Statistics =====================
    void statistics() {
        int reg = 0, pend = 0, transit = 0, deliv = 0;
        for (auto* c = allParcels_.head(); c; c = c->next) {
            switch (c->data->status) {
                case ParcelStatus::REGISTERED: ++reg; break;
                case ParcelStatus::PENDING: ++pend; break;
                case ParcelStatus::IN_TRANSIT: ++transit; break;
                case ParcelStatus::DELIVERED: ++deliv; break;
            }
        }
        std::cout << "\n--- System Statistics ---\n"
                  << "Customers            : " << customers_.size() << "\n"
                  << "Parcels              : " << allParcels_.size() << " (Registered " << reg << ", Pending " << pend
                  << ", In Transit " << transit << ", Delivered " << deliv << ")\n"
                  << "Pending normal queue : " << normal_.size() << "\n"
                  << "Pending urgent heap  : " << urgent_.size() << "\n"
                  << "History entries      : " << history_.size() << "\n"
                  << "Undo stack depth     : " << undo_.size() << "\n"
                  << "Hash table           : " << parcelTable_.size() << " entries, capacity " << parcelTable_.capacity()
                  << ", load factor " << std::fixed << std::setprecision(2) << parcelTable_.loadFactor()
                  << std::defaultfloat << "\n"
                  << "BST height           : " << bst_.height() << "\n"
                  << "AVL height           : " << avl_.height() << " (" << avl_.rotations() << " rotations)\n"
                  << "Network              : " << graph_.vertexCount() << " locations, " << graph_.edgeCount() << " roads\n";
    }

private:
    SinglyLinkedList<Customer> customers_;
    SinglyLinkedList<Parcel*> allParcels_;          // owner of all Parcel objects
    HashTable<Parcel*> parcelTable_;
    BST<Parcel*> bst_;
    AVLTree<Parcel*> avl_;
    Queue<Parcel*> normal_;
    PriorityHeap<Parcel*> urgent_;
    DoublyLinkedList<HistoryEntry> history_;
    Stack<UndoRecord> undo_;
    Graph graph_;
    long arrivalCounter_;
    int nextAutoId_;
    int deliveredCount_;

    // ---------- helpers ----------
    Customer* findCustomer(int id) {
        for (auto* c = customers_.head(); c; c = c->next)
            if (c->data.id == id) return &c->data;
        return nullptr;
    }
    // Case-insensitive location lookup. Returns vertex index or -1.
    int findLocation(const std::string& s) const {
        std::string key = util::toLower(s);
        for (int i = 0; i < graph_.vertexCount(); ++i)
            if (util::toLower(graph_.name(i)) == key) return i;
        return -1;
    }
    void printLocationNames() const {
        std::cout << "Locations: ";
        for (int i = 0; i < graph_.vertexCount(); ++i) std::cout << (i ? ", " : "") << graph_.name(i);
        std::cout << "\n";
    }
    static std::string fmtWeight(double w) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.1f", w);
        return buf;
    }
    static bool better(const Parcel* a, const Parcel* b) {   // dispatch order
        if (a->priority != b->priority) return a->priority > b->priority;
        return a->arrival < b->arrival;
    }
    static void printParcelHeader() {
        std::cout << std::left << std::setw(11) << "Tracking" << std::setw(6) << "Cust" << std::setw(17) << "Source"
                  << std::setw(17) << "Destination" << std::setw(8) << "Wt(kg)" << std::setw(5) << "Pri"
                  << std::setw(12) << "Status" << "Type\n"
                  << std::string(82, '-') << "\n";
    }
    static void printParcelRow(const Parcel* p) {
        const char* type = p->urgent ? "Urgent" : (p->status == ParcelStatus::REGISTERED ? "-" : "Normal");
        std::cout << std::left << std::setw(11) << util::fit(p->trackingId, 11) << std::setw(6) << p->customerId
                  << std::setw(17) << util::fit(p->source, 17) << std::setw(17) << util::fit(p->destination, 17)
                  << std::setw(8) << fmtWeight(p->weight) << std::setw(5) << p->priority << std::setw(12)
                  << statusToString(p->status) << type << "\n";
    }

    // Validates and creates a parcel, registering it in every index. Returns nullptr + err on failure.
    Parcel* createParcel(std::string trk, int custId, const std::string& src, const std::string& dst,
                         double w, int pri, std::string& err) {
        if (trk.empty()) {
            do { trk = "TRK" + std::to_string(nextAutoId_++); } while (parcelTable_.find(trk));
        } else if (parcelTable_.find(trk)) {
            err = "tracking ID '" + trk + "' already exists.";
            return nullptr;
        }
        if (!findCustomer(custId)) { err = "no customer with ID " + std::to_string(custId) + "."; return nullptr; }
        int si = findLocation(src), di = findLocation(dst);
        if (si < 0) { err = "unknown source location '" + src + "'."; return nullptr; }
        if (di < 0) { err = "unknown destination location '" + dst + "'."; return nullptr; }
        if (w <= 0) { err = "weight must be positive."; return nullptr; }
        if (pri < 1 || pri > 5) { err = "priority must be 1-5."; return nullptr; }
        Parcel* p = new Parcel(trk, custId, graph_.name(si), graph_.name(di), w, pri);
        parcelTable_.insert(trk, p);
        bst_.insert(trk, p);
        avl_.insert(trk, p);
        allParcels_.pushBack(p);
        return p;
    }

    void queueParcel(Parcel* p, bool urgent) {
        p->urgent = urgent;
        p->arrival = ++arrivalCounter_;
        p->status = ParcelStatus::PENDING;
        if (urgent) urgent_.insert(p, p->priority, p->arrival);
        else normal_.enqueue(p);
        std::cout << "Parcel " << p->trackingId << " queued as " << (urgent ? "URGENT" : "normal")
                  << " (priority " << p->priority << ").\n";
    }

    void printRoute(int si, int di) {
        if (si < 0 || di < 0) { std::cout << "Route unavailable (location not in network).\n"; return; }
        int n = graph_.vertexCount();
        int* path = new int[n];
        int len = 0;
        int d = shortestPath(graph_, si, di, path, len);
        if (d < 0) {
            std::cout << "No route exists between " << graph_.name(si) << " and " << graph_.name(di) << ".\n";
        } else {
            std::cout << "Recommended Route:\n  ";
            for (int i = 0; i < len; ++i) std::cout << (i ? " -> " : "") << graph_.name(path[i]);
            std::cout << "\nTotal Distance: " << d << " km\n";
        }
        delete[] path;
    }

    // ---------- file loading (format: fields separated by '|', '#' starts a comment) ----------
    static bool nextLine(std::ifstream& in, std::string& line, int& lineNo) {
        while (std::getline(in, line)) {
            ++lineNo;
            line = util::trim(line);
            if (!line.empty() && line[0] != '#') return true;
        }
        return false;
    }
    void loadNetwork(const std::string& path, int& locs, int& roads) {
        std::ifstream in(path.c_str());
        if (!in) { std::cout << "(no " << path << " found; start with an empty network)\n"; return; }
        std::string line, f[4];
        int ln = 0;
        while (nextLine(in, line, ln)) {
            int n = util::splitFields(line, f, 4);
            if (n == 2 && f[0] == "L" && !f[1].empty()) {
                if (graph_.addLocation(f[1]) >= 0) ++locs;
            } else if (n == 4 && f[0] == "R") {
                int w, a = findLocation(f[1]), b = findLocation(f[2]);
                if (a >= 0 && b >= 0 && util::parseInt(f[3], w) && graph_.addRoad(a, b, w)) ++roads;
                else std::cout << path << " line " << ln << ": bad road, skipped.\n";
            } else std::cout << path << " line " << ln << ": unrecognised line, skipped.\n";
        }
    }
    void loadCustomers(const std::string& path, int& count) {
        std::ifstream in(path.c_str());
        if (!in) { std::cout << "(no " << path << " found)\n"; return; }
        std::string line, f[4];
        int ln = 0;
        while (nextLine(in, line, ln)) {
            int id;
            if (util::splitFields(line, f, 4) == 4 && util::parseInt(f[0], id) && id > 0 && !findCustomer(id)) {
                customers_.pushBack(Customer(id, f[1], f[2], f[3]));
                ++count;
            } else std::cout << path << " line " << ln << ": bad or duplicate customer, skipped.\n";
        }
    }
    void loadParcels(const std::string& path, int& count) {
        std::ifstream in(path.c_str());
        if (!in) { std::cout << "(no " << path << " found)\n"; return; }
        std::string line, f[7];
        int ln = 0;
        while (nextLine(in, line, ln)) {
            int cust, pri;
            double w;
            if (util::splitFields(line, f, 7) < 6 || !util::parseInt(f[1], cust) || !util::parseDouble(f[4], w) ||
                !util::parseInt(f[5], pri)) {
                std::cout << path << " line " << ln << ": malformed parcel, skipped.\n";
                continue;
            }
            std::string err;
            Parcel* p = createParcel(f[0], cust, f[2], f[3], w, pri, err);
            if (!p) { std::cout << path << " line " << ln << ": " << err << " Skipped.\n"; continue; }
            ++count;
            if (f[6] == "N" || f[6] == "n") queueParcelQuiet(p, false);
            else if (f[6] == "U" || f[6] == "u") queueParcelQuiet(p, true);
        }
    }
    void queueParcelQuiet(Parcel* p, bool urgent) {
        p->urgent = urgent;
        p->arrival = ++arrivalCounter_;
        p->status = ParcelStatus::PENDING;
        if (urgent) urgent_.insert(p, p->priority, p->arrival);
        else normal_.enqueue(p);
    }
};
