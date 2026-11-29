#pragma once
#include <string>

enum class ParcelStatus { REGISTERED, PENDING, IN_TRANSIT, DELIVERED };

inline const char* statusToString(ParcelStatus s) {
    switch (s) {
        case ParcelStatus::REGISTERED: return "Registered";
        case ParcelStatus::PENDING:    return "Pending";
        case ParcelStatus::IN_TRANSIT: return "In Transit";
        case ParcelStatus::DELIVERED:  return "Delivered";
    }
    return "Unknown";
}

struct Customer {
    int id;
    std::string name;
    std::string phone;
    std::string address;
    Customer(int i = 0, const std::string& n = "", const std::string& p = "",
             const std::string& a = "")
        : id(i), name(n), phone(p), address(a) {}
};

struct Parcel {
    std::string trackingId;
    int customerId;
    std::string source;
    std::string destination;
    double weight;
    int priority;          // higher value = more urgent
    ParcelStatus status;
    long arrival;          // arrival sequence number (tie-breaker)
    bool urgent;           // requested through the urgent (heap) channel
    Parcel(const std::string& t = "", int c = 0, const std::string& s = "",
           const std::string& d = "", double w = 0.0, int p = 0)
        : trackingId(t), customerId(c), source(s), destination(d), weight(w),
          priority(p), status(ParcelStatus::REGISTERED), arrival(0), urgent(false) {}
};
