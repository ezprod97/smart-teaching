// 哈夫曼树 / 哈夫曼编码 (Chapter 6).
// Static array of 2n-1 nodes as in the textbook: leaves 0..n-1, merged nodes n..2n-2.
// Each step merges the two smallest weights (taken from a min-heap). Used to compress
// SMS notifications, which shows the code length saved compared with 8-bit bytes.
#pragma once
#include <string>
#include "PriorityQueue.h"
#include "SeqList.h"

namespace ds {

class Huffman {
public:
    struct HNode { long w = 0; int parent = -1, l = -1, r = -1; unsigned char sym = 0; };

    // Build from text: one leaf per distinct byte.
    void build(const std::string& text) {
        nodes_.clear(); codes_.clear(); for (int i = 0; i < 256; ++i) { leafOf_[i] = -1; }
        long freq[256] = {0};
        for (unsigned char c : text) ++freq[c];
        for (int c = 0; c < 256; ++c) if (freq[c]) { leafOf_[c] = nodes_.size(); HNode h; h.w = freq[c]; h.sym = (unsigned char)c; nodes_.push_back(h); }
        int n = nodes_.size();
        if (n == 0) return;
        if (n == 1) { codes_.push_back("0"); return; }
        auto less = [this](int a, int b) { return nodes_[a].w > nodes_[b].w || (nodes_[a].w == nodes_[b].w && a > b); };  // min-heap
        PriorityQueue<int, decltype(less)> pq(less);
        for (int i = 0; i < n; ++i) pq.push(i);
        while (pq.size() > 1) {
            int a = pq.pop(), b = pq.pop();
            HNode p; p.w = nodes_[a].w + nodes_[b].w; p.l = a; p.r = b;
            int id = nodes_.size(); nodes_.push_back(p);
            nodes_[a].parent = id; nodes_[b].parent = id;
            pq.push(id);
        }
        // Code of leaf i: walk up to the root, prepend 0 for a left child, 1 for a right child.
        for (int i = 0; i < n; ++i) {
            std::string code;
            for (int c = i, f = nodes_[i].parent; f != -1; c = f, f = nodes_[f].parent) code.insert(code.begin(), nodes_[f].l == c ? '0' : '1');
            codes_.push_back(code);
        }
    }
    std::string encode(const std::string& text) const {
        std::string bits;
        for (unsigned char c : text) bits += codes_[leafOf_[c]];
        return bits;
    }
    std::string decode(const std::string& bits) const {
        std::string out; int n = codes_.size();
        if (n == 1) { for (size_t i = 0; i < bits.size(); ++i) out += char(nodes_[0].sym); return out; }
        int root = nodes_.size() - 1, p = root;
        for (char b : bits) {
            p = (b == '0') ? nodes_[p].l : nodes_[p].r;
            if (nodes_[p].l == -1) { out += char(nodes_[p].sym); p = root; }
        }
        return out;
    }
    // WPL = sum of weight * code length = total encoded bits.
    long wpl() const { long s = 0; for (int i = 0; i < codes_.size(); ++i) s += nodes_[i].w * (long)codes_[i].size(); return s; }
    int leaves() const { return codes_.size(); }
    int nodeCount() const { return nodes_.size(); }     // 2n - 1

private:
    SeqList<HNode> nodes_;
    SeqList<std::string> codes_;
    int leafOf_[256];
};

}  // namespace ds
