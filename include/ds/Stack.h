// 链栈 Linked stack (Chapter 3): LIFO, push/pop at the top (head).
#pragma once
#include <stdexcept>

namespace ds {

template <class T>
class LinkedStack {
    struct Node { T data; Node* next; };
public:
    LinkedStack() = default;
    LinkedStack(const LinkedStack&) = delete;
    LinkedStack& operator=(const LinkedStack&) = delete;
    ~LinkedStack() { while (!empty()) pop(); }

    bool empty() const { return top_ == nullptr; }
    int size() const { return n_; }
    void push(const T& x) { top_ = new Node{x, top_}; ++n_; }   // p->next = top; top = p;
    T pop() {                                                    // q = top; top = top->next; free(q);
        if (!top_) throw std::underflow_error("pop on empty stack (下溢)");
        Node* q = top_; T x = q->data; top_ = q->next; delete q; --n_;
        return x;
    }
    T& top() { if (!top_) throw std::underflow_error("top on empty stack"); return top_->data; }
    const T& top() const { if (!top_) throw std::underflow_error("top on empty stack"); return top_->data; }

private:
    Node* top_ = nullptr;
    int n_ = 0;
};

}  // namespace ds
