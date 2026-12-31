// 单链表 with 头结点 (Chapter 2).
// Insert/delete by changing pointers, no shifting; no random access.
#pragma once
#include <utility>

namespace ds {

template <class T>
class LinkedList {
    struct Node { T data; Node* next; };
public:
    LinkedList() { head_ = new Node{T(), nullptr}; tail_ = head_; }
    LinkedList(const LinkedList& o) : LinkedList() { for (Node* p = o.head_->next; p; p = p->next) push_back(p->data); }
    LinkedList& operator=(const LinkedList& o) {
        if (this != &o) { clear(); for (Node* p = o.head_->next; p; p = p->next) push_back(p->data); }
        return *this;
    }
    ~LinkedList() { clear(); delete head_; }

    int size() const { return n_; }
    bool empty() const { return head_->next == nullptr; }

    void push_front(const T& x) {            // s->next = head->next; head->next = s;
        Node* s = new Node{x, head_->next};
        head_->next = s;
        if (tail_ == head_) tail_ = s;
        ++n_;
    }
    void push_back(const T& x) {             // tail->next = s; tail = s;
        Node* s = new Node{x, nullptr};
        tail_->next = s; tail_ = s; ++n_;
    }
    // Delete every node matching p: q = p->next; p->next = q->next; delete q;
    template <class Pred> int removeIf(Pred pred) {
        int cnt = 0;
        Node* p = head_;
        while (p->next) {
            if (pred(p->next->data)) {
                Node* q = p->next; p->next = q->next;
                if (q == tail_) tail_ = p;
                delete q; ++cnt; --n_;
            } else p = p->next;
        }
        return cnt;
    }
    // 单链表倒置 by head insertion (头插法), O(n) time, O(1) space.
    void reverse() {
        Node* p = head_->next; head_->next = nullptr; tail_ = p ? p : head_;
        while (p) { Node* q = p; p = p->next; q->next = head_->next; head_->next = q; }
    }
    void clear() {
        Node* p = head_->next;
        while (p) { Node* q = p; p = p->next; delete q; }
        head_->next = nullptr; tail_ = head_; n_ = 0;
    }
    template <class F> void forEach(F f) const { for (Node* p = head_->next; p; p = p->next) f(p->data); }
    template <class F> void forEachMut(F f) { for (Node* p = head_->next; p; p = p->next) f(p->data); }
    template <class Pred> T* find(Pred pred) { for (Node* p = head_->next; p; p = p->next) if (pred(p->data)) return &p->data; return nullptr; }

private:
    Node* head_;
    Node* tail_;
    int n_ = 0;
};

}  // namespace ds
