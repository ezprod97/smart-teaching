// 循环队列 Circular queue (Chapter 3), one slot left empty.
//   empty: front == rear      full: (rear + 1) % M == front
//   length: (rear - front + M) % M
// When full it doubles its array instead of refusing (no 假溢出 / no overflow).
#pragma once
#include <stdexcept>
#include <utility>

namespace ds {

template <class T>
class CircularQueue {
public:
    explicit CircularQueue(int m = 16) : m_(m < 2 ? 2 : m) { a_ = new T[m_]; }
    CircularQueue(const CircularQueue& o) : m_(o.m_), front_(o.front_), rear_(o.rear_) {
        a_ = new T[m_];
        for (int i = front_; i != rear_; i = (i + 1) % m_) a_[i] = o.a_[i];
    }
    CircularQueue(CircularQueue&& o) : CircularQueue(2) { swap(o); }      // o is left as a valid empty queue
    CircularQueue& operator=(CircularQueue o) { swap(o); return *this; }   // copy (or move) and swap
    ~CircularQueue() { delete[] a_; }

    bool empty() const { return front_ == rear_; }
    bool full() const { return (rear_ + 1) % m_ == front_; }
    int size() const { return (rear_ - front_ + m_) % m_; }
    int capacity() const { return m_ - 1; }

    void enqueue(const T& x) {
        if (full()) grow();
        a_[rear_] = x; rear_ = (rear_ + 1) % m_;
    }
    T dequeue() {
        if (empty()) throw std::underflow_error("dequeue on empty queue");
        T x = std::move(a_[front_]); front_ = (front_ + 1) % m_;
        return x;
    }
    T& front() { if (empty()) throw std::underflow_error("front on empty queue"); return a_[front_]; }
    // i-th element from the front (0-based), for listing without dequeuing.
    const T& peek(int i) const { return a_[(front_ + i) % m_]; }

private:
    void swap(CircularQueue& o) { std::swap(a_, o.a_); std::swap(m_, o.m_); std::swap(front_, o.front_); std::swap(rear_, o.rear_); }
    void grow() {
        int nm = m_ * 2; T* b = new T[nm]; int k = 0;
        for (int i = front_; i != rear_; i = (i + 1) % m_) b[k++] = std::move(a_[i]);
        delete[] a_; a_ = b; m_ = nm; front_ = 0; rear_ = k;
    }
    T* a_;
    int m_;
    int front_ = 0, rear_ = 0;
};

}  // namespace ds
