#pragma once
// Custom array-based binary max-heap for urgent deliveries.
// Higher priority first; equal priority resolved by earlier arrival (FIFO).

template <typename T>
class PriorityHeap {
    struct Entry {
        T item;
        int priority;
        long seq;
    };

public:
    PriorityHeap() : data_(nullptr), size_(0), cap_(0), nextSeq_(0) {}
    ~PriorityHeap() { delete[] data_; }
    PriorityHeap(const PriorityHeap&) = delete;
    PriorityHeap& operator=(const PriorityHeap&) = delete;

    // seq < 0: assign next arrival number. Pass an explicit seq to restore an item's
    // original arrival position (used by undo).
    void insert(const T& item, int priority, long seq = -1) {   // O(log n)
        if (size_ == cap_) grow();
        data_[size_].item = item;
        data_[size_].priority = priority;
        data_[size_].seq = seq < 0 ? nextSeq_++ : seq;
        siftUp(size_);
        ++size_;
    }
    bool extractMax(T& out) {                          // O(log n)
        if (size_ == 0) return false;
        out = data_[0].item;
        --size_;
        if (size_ > 0) {
            data_[0] = data_[size_];
            siftDown(0);
        }
        return true;
    }
    bool peek(T& out) const {                          // O(1)
        if (size_ == 0) return false;
        out = data_[0].item;
        return true;
    }
    // Visit entries in internal heap-array order (not sorted).
    template <typename F>
    void forEach(F f) const {
        for (int i = 0; i < size_; ++i) f(data_[i].item, data_[i].priority);
    }
    bool empty() const { return size_ == 0; }
    int size() const { return size_; }

private:
    Entry* data_;
    int size_;
    int cap_;
    long nextSeq_;

    static bool better(const Entry& a, const Entry& b) {
        if (a.priority != b.priority) return a.priority > b.priority;
        return a.seq < b.seq;
    }
    void grow() {
        int newCap = cap_ == 0 ? 8 : cap_ * 2;
        Entry* nd = new Entry[newCap];
        for (int i = 0; i < size_; ++i) nd[i] = data_[i];
        delete[] data_;
        data_ = nd;
        cap_ = newCap;
    }
    void swapAt(int i, int j) { Entry t = data_[i]; data_[i] = data_[j]; data_[j] = t; }
    void siftUp(int i) {
        while (i > 0) {
            int p = (i - 1) / 2;
            if (better(data_[i], data_[p])) { swapAt(i, p); i = p; }
            else break;
        }
    }
    void siftDown(int i) {
        for (;;) {
            int l = 2 * i + 1, r = l + 1, best = i;
            if (l < size_ && better(data_[l], data_[best])) best = l;
            if (r < size_ && better(data_[r], data_[best])) best = r;
            if (best == i) break;
            swapAt(i, best);
            i = best;
        }
    }
};
