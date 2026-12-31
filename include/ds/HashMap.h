// 哈希表 with 链地址法 (chaining) (Chapter 9).
// H(key) = BKDR string hash MOD p, p = a prime table length.
// Load factor α = n / m; the table rehashes when α > 0.75. Chaining has no 聚集 (clustering).
#pragma once
#include <string>

namespace ds {

template <class V>
class HashMap {
    struct Node { std::string key; V val; Node* next; };
public:
    explicit HashMap(int m = 53) { init(nextPrime(m)); }
    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;
    ~HashMap() { destroy(); }

    int size() const { return n_; }
    int buckets() const { return m_; }
    double loadFactor() const { return double(n_) / m_; }

    V* get(const std::string& k) const {
        for (Node* p = t_[hash(k) % m_]; p; p = p->next) if (p->key == k) return &p->val;
        return nullptr;
    }
    // Returns the value for k, inserting a default one if missing.
    V& getOrAdd(const std::string& k) {
        if (V* v = get(k)) return *v;
        if (double(n_ + 1) / m_ > 0.75) rehash(nextPrime(m_ * 2));
        unsigned b = hash(k) % m_;
        t_[b] = new Node{k, V(), t_[b]}; ++n_;
        return t_[b]->val;
    }
    void put(const std::string& k, const V& v) { getOrAdd(k) = v; }
    bool remove(const std::string& k) {
        Node** pp = &t_[hash(k) % m_];
        while (*pp) { if ((*pp)->key == k) { Node* q = *pp; *pp = q->next; delete q; --n_; return true; } pp = &(*pp)->next; }
        return false;
    }
    template <class F> void forEach(F f) const { for (int b = 0; b < m_; ++b) for (Node* p = t_[b]; p; p = p->next) f(p->key, p->val); }
    void clear() { destroy(); init(53); }

    // ASL for successful search = (sum of each key's position in its chain) / n.
    double aslSuccess() const {
        if (!n_) return 0;
        long s = 0;
        for (int b = 0; b < m_; ++b) { int d = 1; for (Node* p = t_[b]; p; p = p->next) s += d++; }
        return double(s) / n_;
    }

    static unsigned hash(const std::string& s) { unsigned h = 0; for (unsigned char c : s) h = h * 131 + c; return h; }

private:
    static bool isPrime(int x) { if (x < 2) return false; for (int d = 2; d * d <= x; ++d) if (x % d == 0) return false; return true; }
    static int nextPrime(int x) { while (!isPrime(x)) ++x; return x; }
    void init(int m) { m_ = m; n_ = 0; t_ = new Node*[m_]; for (int i = 0; i < m_; ++i) t_[i] = nullptr; }
    void destroy() { for (int b = 0; b < m_; ++b) { Node* p = t_[b]; while (p) { Node* q = p; p = p->next; delete q; } } delete[] t_; t_ = nullptr; }
    void rehash(int nm) {
        Node** old = t_; int om = m_;
        t_ = new Node*[nm]; m_ = nm; for (int i = 0; i < m_; ++i) t_[i] = nullptr;
        for (int b = 0; b < om; ++b) {
            Node* p = old[b];
            while (p) { Node* nx = p->next; unsigned nb = hash(p->key) % m_; p->next = t_[nb]; t_[nb] = p; p = nx; }
        }
        delete[] old;
    }
    Node** t_ = nullptr;
    int m_ = 0, n_ = 0;
};

}  // namespace ds
