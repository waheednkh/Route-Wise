#include <iostream>
#include <string>
#include "RouteWise.h"

static void printMenu() {
    std::cout << "\n=========================================\n"
              << " ROUTEWISE DELIVERY SYSTEM\n"
              << "=========================================\n"
              << "1. Register Customer\n"
              << "2. Register Parcel\n"
              << "3. Search Parcel\n"
              << "4. Add Normal Delivery Request\n"
              << "5. Add Urgent Delivery Request\n"
              << "6. Process Next Delivery\n"
              << "7. Mark Parcel as Delivered\n"
              << "8. Undo Last Operation\n"
              << "9. Display Pending Deliveries\n"
              << "10. Display Parcel Records\n"
              << "11. Display City Network\n"
              << "12. BFS Network Traversal\n"
              << "13. DFS Network Traversal\n"
              << "14. Find Shortest Delivery Route\n"
              << "15. Generate Minimum Delivery Network\n"
              << "16. Compare BST and AVL Performance\n"
              << "17. Display System Statistics\n"
              << "18. Exit\n";
}

// Usage: routewise [data_folder]   (folder containing network.txt, customers.txt, parcels.txt)
int main(int argc, char** argv) {
    RouteWise app;
    app.loadData(argc > 1 ? argv[1] : ".");
    for (;;) {
        printMenu();
        int choice = util::readInt("Enter choice (1-18): ", 1, 18);
        if (util::eofFlag()) break;
        switch (choice) {
            case 1: app.registerCustomer(); break;
            case 2: app.registerParcel(); break;
            case 3: app.searchParcel(); break;
            case 4: app.addRequest(false); break;
            case 5: app.addRequest(true); break;
            case 6: app.processNext(); break;
            case 7: app.markDelivered(); break;
            case 8: app.undoLast(); break;
            case 9: app.displayPending(); break;
            case 10: app.displayRecords(); break;
            case 11: app.networkMenu(); break;
            case 12: app.traversal(true); break;
            case 13: app.traversal(false); break;
            case 14: app.shortestRoute(); break;
            case 15: app.minimumNetwork(); break;
            case 16: app.compareTrees(); break;
            case 17: app.statistics(); break;
            case 18: std::cout << "Goodbye!\n"; return 0;
        }
        if (util::eofFlag()) break;
    }
    return 0;
}
