// 稀疏矩阵 三元组表 + 行辅助向量 rpos (Chapter 5).
// Rows and columns are 1-based like the slides. Only nonzero entries are stored,
// sorted by (row, col). tu = number of nonzeros.
// rpos[i] = index in data of row i's first entry; row i occupies [rpos[i], rpos[i+1]).
// transpose() is the 快速转置 with num[] / cpot[]: O(nu + tu).
#pragma once
#include <stdexcept>
#include "SeqList.h"

namespace ds {

template <class T>
class SparseMatrix {
public:
    struct Triple { int i = 0, j = 0; T e{}; };

    SparseMatrix(int mu = 0, int nu = 0) : mu_(mu), nu_(nu) {}

    int rows() const { return mu_; }
    int cols() const { return nu_; }
    int nonzeros() const { return data_.size(); }   // tu
    const SeqList<Triple>& triples() const { return data_; }
    void resize(int mu, int nu) { mu_ = mu; nu_ = nu; dirty_ = true; }

    // Set A[i][j] = v (v == T() removes the entry). Keeps triples ordered.
    void set(int i, int j, const T& v) {
        check(i, j);
        int pos = lowerBound(i, j);
        bool found = pos < data_.size() && data_[pos].i == i && data_[pos].j == j;
        if (v == T()) { if (found) { data_.erase(pos); dirty_ = true; } return; }
        if (found) data_[pos].e = v;
        else { data_.insert(pos, Triple{i, j, v}); dirty_ = true; }
    }
    T get(int i, int j) const {
        check(i, j);
        int pos = lowerBound(i, j);
        return (pos < data_.size() && data_[pos].i == i && data_[pos].j == j) ? data_[pos].e : T();
    }
    // Entries of row i through rpos: no scan of other rows.
    template <class F> void forRow(int i, F f) const {
        buildRpos();
        for (int p = rpos_[i]; p < rpos_[i + 1]; ++p) f(data_[p].j, data_[p].e);
    }
    int rowCount(int i) const { buildRpos(); return rpos_[i + 1] - rpos_[i]; }
    const SeqList<int>& rpos() const { buildRpos(); return rpos_; }

    // 快速转置: num[col] counts entries per column, cpot[col] = where column col starts.
    SparseMatrix transpose() const {
        SparseMatrix t(nu_, mu_);
        int tu = data_.size();
        t.data_.reserve(tu);
        for (int k = 0; k < tu; ++k) t.data_.push_back(Triple{});
        if (tu) {
            SeqList<int> num, cpot;
            for (int c = 0; c <= nu_ + 1; ++c) { num.push_back(0); cpot.push_back(0); }
            for (int p = 0; p < tu; ++p) ++num[data_[p].j];
            cpot[1] = 0;
            for (int c = 2; c <= nu_; ++c) cpot[c] = cpot[c - 1] + num[c - 1];
            for (int p = 0; p < tu; ++p) {
                int col = data_[p].j, q = cpot[col]++;
                t.data_[q] = Triple{data_[p].j, data_[p].i, data_[p].e};
            }
        }
        t.dirty_ = true;
        return t;
    }

private:
    void check(int i, int j) const { if (i < 1 || i > mu_ || j < 1 || j > nu_) throw std::out_of_range("SparseMatrix index"); }
    int lowerBound(int i, int j) const {            // 折半查找 on (i, j)
        int lo = 0, hi = data_.size();
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            const Triple& t = data_[mid];
            if (t.i < i || (t.i == i && t.j < j)) lo = mid + 1; else hi = mid;
        }
        return lo;
    }
    void buildRpos() const {                        // rpos[1] = 0; rpos[r] = rpos[r-1] + num[r-1]
        if (!dirty_) return;
        rpos_.clear();
        for (int r = 0; r <= mu_ + 1; ++r) rpos_.push_back(0);
        for (int p = 0; p < data_.size(); ++p) ++rpos_[data_[p].i + 1];
        for (int r = 1; r <= mu_ + 1; ++r) rpos_[r] += rpos_[r - 1];
        dirty_ = false;
    }
    int mu_, nu_;
    SeqList<Triple> data_;
    mutable SeqList<int> rpos_;
    mutable bool dirty_ = true;
};

}  // namespace ds
