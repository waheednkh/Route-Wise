#pragma once
#include <string>
// Custom open-addressing hash table with linear probing and tombstones.
// Key: tracking ID (string). Value: any type V (e.g. Parcel*).

template <typename V>
class HashTable {
    enum State { EMPTY, OCCUPIED, DELETED };
    struct Slot {
        std::string key;
        V value;
        State state;
        Slot() : value(), state(EMPTY) {}
    };

public:
    explicit HashTable(int capacity = 16)
        : slots_(nullptr), cap_(capacity < 8 ? 8 : capacity), used_(0), live_(0),
          lastProbes_(0) {
        slots_ = new Slot[cap_];
    }
    ~HashTable() { delete[] slots_; }
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    bool insert(const std::string& key, const V& value) {   // avg O(1)
        if ((used_ + 1) * 10 > cap_ * 6) rehash(cap_ * 2);   // load factor 0.6
        int firstDeleted = -1;
        int idx = hash(key);
        for (int i = 0; i < cap_; ++i) {
            int p = (idx + i) % cap_;
            if (slots_[p].state == OCCUPIED) {
                if (slots_[p].key == key) return false;      // duplicate
            } else if (slots_[p].state == DELETED) {
                if (firstDeleted < 0) firstDeleted = p;
            } else {                                          // EMPTY
                int target = firstDeleted >= 0 ? firstDeleted : p;
                if (firstDeleted < 0) ++used_;
                slots_[target].key = key;
                slots_[target].value = value;
                slots_[target].state = OCCUPIED;
                ++live_;
                return true;
            }
        }
        if (firstDeleted >= 0) {
            slots_[firstDeleted].key = key;
            slots_[firstDeleted].value = value;
            slots_[firstDeleted].state = OCCUPIED;
            ++live_;
            return true;
        }
        return false;
    }

    V* find(const std::string& key) {                        // avg O(1)
        int idx = hash(key);
        lastProbes_ = 0;
        for (int i = 0; i < cap_; ++i) {
            int p = (idx + i) % cap_;
            ++lastProbes_;
            if (slots_[p].state == EMPTY) return nullptr;
            if (slots_[p].state == OCCUPIED && slots_[p].key == key)
                return &slots_[p].value;
        }
        return nullptr;
    }

    bool remove(const std::string& key) {                    // avg O(1)
        int idx = hash(key);
        for (int i = 0; i < cap_; ++i) {
            int p = (idx + i) % cap_;
            if (slots_[p].state == EMPTY) return false;
            if (slots_[p].state == OCCUPIED && slots_[p].key == key) {
                slots_[p].state = DELETED;
                --live_;
                return true;
            }
        }
        return false;
    }

    template <typename F>
    void forEach(F f) const {
        for (int i = 0; i < cap_; ++i)
            if (slots_[i].state == OCCUPIED) f(slots_[i].key, slots_[i].value);
    }

    int size() const { return live_; }
    int capacity() const { return cap_; }
    int lastProbeCount() const { return lastProbes_; }
    double loadFactor() const { return (double)live_ / cap_; }

private:
    Slot* slots_;
    int cap_;
    int used_;   // OCCUPIED + DELETED slots
    int live_;   // OCCUPIED slots
    int lastProbes_;

    int hash(const std::string& key) const {                 // djb2
        unsigned long h = 5381;
        for (size_t i = 0; i < key.size(); ++i)
            h = ((h << 5) + h) + (unsigned char)key[i];
        h ^= h >> 16;                                         // mix bits so sequential IDs
        h *= 2654435761UL;                                    // (TRK1001, TRK1002...) spread out
        h ^= h >> 13;
        return (int)(h % (unsigned long)cap_);
    }
    void rehash(int newCap) {
        Slot* old = slots_;
        int oldCap = cap_;
        slots_ = new Slot[newCap];
        cap_ = newCap;
        used_ = 0;
        live_ = 0;
        for (int i = 0; i < oldCap; ++i)
            if (old[i].state == OCCUPIED) insert(old[i].key, old[i].value);
        delete[] old;
    }
};
