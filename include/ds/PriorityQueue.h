// Heap-based priority queue (Chapter 10, 堆).
// Max-heap on a[1..n] (a[0] unused, as in the slides): k_i >= k_2i and k_i >= k_2i+1.
// Less(a, b) == true means a has LOWER priority than b.
#pragma once
#include <stdexcept>
#include <utility>
#include "SeqList.h"

namespace ds {

template <class T, class Less>
class PriorityQueue {
public:
    explicit PriorityQueue(Less less = Less()) : less_(less) { a_.push_back(T()); }
    int size() const { return a_.size() - 1; }
    bool empty() const { return size() == 0; }

    void push(const T& x) {           // add at the end, sift up
        a_.push_back(x);
        int i = size();
        while (i > 1 && less_(a_[i / 2], a_[i])) { std::swap(a_[i / 2], a_[i]); i /= 2; }
    }
    const T& top() const { if (empty()) throw std::underflow_error("empty PriorityQueue"); return a_[1]; }
    T pop() {                         // move last to the root, sift down
        if (empty()) throw std::underflow_error("empty PriorityQueue");
        T x = a_[1];
        a_[1] = a_[size()]; a_.pop_back();
        siftDown(1);
        return x;
    }

private:
    void siftDown(int k) {
        int n = size();
        while (2 * k <= n) {
            int j = 2 * k;
            if (j < n && less_(a_[j], a_[j + 1])) ++j;  // larger child
            if (!less_(a_[k], a_[j])) break;
            std::swap(a_[k], a_[j]); k = j;
        }
    }
    SeqList<T> a_;
    Less less_;
};

}  // namespace ds
