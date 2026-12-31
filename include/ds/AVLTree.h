// 平衡二叉排序树 AVL tree (Chapters 6 and 9).
// BST property: left < root < right; inorder traversal gives keys in ascending order.
// Balance factor h(L) - h(R) in {-1, 0, 1}; LL -> right rotation, RR -> left rotation,
// LR -> left then right, RL -> right then left. Search / insert / delete: O(log n).
#pragma once

namespace ds {

template <class K, class V>
class AVLTree {
    struct Node { K key; V val; int h; Node* l; Node* r; };
public:
    AVLTree() = default;
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;
    ~AVLTree() { destroy(root_); }

    int size() const { return n_; }
    int height() const { return h(root_); }
    int rotations() const { return rotations_; }
    void clear() { destroy(root_); root_ = nullptr; n_ = 0; }

    void insert(const K& k, const V& v) { root_ = insert(root_, k, v); }
    bool remove(const K& k) { bool ok = false; root_ = remove(root_, k, ok); if (ok) --n_; return ok; }
    // Returns nullptr if absent. Counts comparisons for ASL experiments.
    V* find(const K& k, int* comparisons = nullptr) const {
        Node* p = root_; int c = 0;
        while (p) {
            ++c;
            if (k < p->key) p = p->l; else if (p->key < k) p = p->r;
            else { if (comparisons) *comparisons = c; return &p->val; }
        }
        if (comparisons) *comparisons = c;
        return nullptr;
    }
    template <class F> void inorder(F f) const { inorder(root_, f); }      // LDR: ascending keys
    // Visit keys in [lo, hi] only (range query that prunes subtrees).
    template <class F> void range(const K& lo, const K& hi, F f) const { range(root_, lo, hi, f); }

private:
    static int h(Node* p) { return p ? p->h : 0; }
    static void up(Node* p) { int a = h(p->l), b = h(p->r); p->h = 1 + (a > b ? a : b); }
    Node* rotR(Node* y) { Node* x = y->l; y->l = x->r; x->r = y; up(y); up(x); ++rotations_; return x; }
    Node* rotL(Node* x) { Node* y = x->r; x->r = y->l; y->l = x; up(x); up(y); ++rotations_; return y; }
    Node* balance(Node* p) {
        up(p);
        int bf = h(p->l) - h(p->r);
        if (bf > 1) {
            if (h(p->l->l) < h(p->l->r)) p->l = rotL(p->l);   // LR
            return rotR(p);                                     // LL
        }
        if (bf < -1) {
            if (h(p->r->r) < h(p->r->l)) p->r = rotR(p->r);   // RL
            return rotL(p);                                     // RR
        }
        return p;
    }
    Node* insert(Node* p, const K& k, const V& v) {
        if (!p) { ++n_; return new Node{k, v, 1, nullptr, nullptr}; }
        if (k < p->key) p->l = insert(p->l, k, v);
        else if (p->key < k) p->r = insert(p->r, k, v);
        else { p->val = v; return p; }
        return balance(p);
    }
    // Delete: leaf / one child / two children (replace with inorder predecessor).
    Node* remove(Node* p, const K& k, bool& ok) {
        if (!p) return nullptr;
        if (k < p->key) p->l = remove(p->l, k, ok);
        else if (p->key < k) p->r = remove(p->r, k, ok);
        else {
            ok = true;
            if (!p->l || !p->r) { Node* c = p->l ? p->l : p->r; delete p; return c; }
            Node* q = p->l; while (q->r) q = q->r;        // rightmost of left subtree
            p->key = q->key; p->val = q->val;
            bool dummy = false; p->l = remove(p->l, q->key, dummy);
        }
        return balance(p);
    }
    template <class F> static void inorder(Node* p, F& f) { if (!p) return; inorder(p->l, f); f(p->key, p->val); inorder(p->r, f); }
    template <class F> static void range(Node* p, const K& lo, const K& hi, F& f) {
        if (!p) return;
        if (lo < p->key) range(p->l, lo, hi, f);
        if (!(p->key < lo) && !(hi < p->key)) f(p->key, p->val);
        if (p->key < hi) range(p->r, lo, hi, f);
    }
    static void destroy(Node* p) { if (!p) return; destroy(p->l); destroy(p->r); delete p; }

    Node* root_ = nullptr;
    int n_ = 0;
    int rotations_ = 0;
};

}  // namespace ds
