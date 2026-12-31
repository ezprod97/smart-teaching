// 顺序表 Sequential list (Chapter 2).
// Contiguous storage, O(1) random access, insert/erase shift elements.
// Loc(a_i) = Loc(a_0) + i * sizeof(T)
#pragma once
#include <stdexcept>
#include <utility>

namespace ds {

template <class T>
class SeqList {
public:
    SeqList() = default;
    explicit SeqList(int capacity) { reserve(capacity); }
    SeqList(const SeqList& o) { copyFrom(o); }
    SeqList(SeqList&& o) noexcept : a_(o.a_), n_(o.n_), cap_(o.cap_) { o.a_ = nullptr; o.n_ = o.cap_ = 0; }
    SeqList& operator=(const SeqList& o) { if (this != &o) { delete[] a_; a_ = nullptr; n_ = cap_ = 0; copyFrom(o); } return *this; }
    SeqList& operator=(SeqList&& o) noexcept {
        if (this != &o) { delete[] a_; a_ = o.a_; n_ = o.n_; cap_ = o.cap_; o.a_ = nullptr; o.n_ = o.cap_ = 0; }
        return *this;
    }
    ~SeqList() { delete[] a_; }

    int size() const { return n_; }
    bool empty() const { return n_ == 0; }
    void clear() { n_ = 0; }

    void reserve(int cap) {
        if (cap <= cap_) return;
        T* b = new T[cap];
        for (int i = 0; i < n_; ++i) b[i] = std::move(a_[i]);
        delete[] a_; a_ = b; cap_ = cap;
    }

    void push_back(const T& x) { if (n_ == cap_) reserve(cap_ ? cap_ * 2 : 8); a_[n_++] = x; }
    void push_back(T&& x) { if (n_ == cap_) reserve(cap_ ? cap_ * 2 : 8); a_[n_++] = std::move(x); }
    void pop_back() { if (n_ == 0) throw std::out_of_range("pop_back on empty SeqList"); --n_; }

    // Insert before position i (0-based): moves n - i elements, average n/2.
    void insert(int i, const T& x) {
        if (i < 0 || i > n_) throw std::out_of_range("SeqList::insert");
        if (n_ == cap_) reserve(cap_ ? cap_ * 2 : 8);
        for (int j = n_; j > i; --j) a_[j] = std::move(a_[j - 1]);
        a_[i] = x; ++n_;
    }
    // Erase position i: moves n - i - 1 elements, average (n-1)/2.
    void erase(int i) {
        if (i < 0 || i >= n_) throw std::out_of_range("SeqList::erase");
        for (int j = i; j < n_ - 1; ++j) a_[j] = std::move(a_[j + 1]);
        --n_;
    }

    T& operator[](int i) { return a_[i]; }
    const T& operator[](int i) const { return a_[i]; }
    T& at(int i) { if (i < 0 || i >= n_) throw std::out_of_range("SeqList::at"); return a_[i]; }
    const T& at(int i) const { if (i < 0 || i >= n_) throw std::out_of_range("SeqList::at"); return a_[i]; }
    T& back() { return a_[n_ - 1]; }

    // Sequential search 顺序查找: ASL = (n+1)/2.
    template <class Pred> int indexOf(Pred p) const { for (int i = 0; i < n_; ++i) if (p(a_[i])) return i; return -1; }
    bool contains(const T& x) const { for (int i = 0; i < n_; ++i) if (a_[i] == x) return true; return false; }

    T* begin() { return a_; }
    T* end() { return a_ + n_; }
    const T* begin() const { return a_; }
    const T* end() const { return a_ + n_; }
    T* data() { return a_; }

private:
    void copyFrom(const SeqList& o) { reserve(o.n_); for (int i = 0; i < o.n_; ++i) a_[i] = o.a_[i]; n_ = o.n_; }
    T* a_ = nullptr;
    int n_ = 0, cap_ = 0;
};

}  // namespace ds
