// 有向图 with 邻接表 (adjacency list) (Chapter 7).
// Used for course prerequisites: an AOV net for 拓扑排序, an AOE net for 关键路径,
// BFS (with the circular queue) for "everything that depends on this course".
#pragma once
#include "LinkedList.h"
#include "Queue.h"
#include "SeqList.h"
#include "Stack.h"

namespace ds {

class Graph {
public:
    struct Edge { int to = 0; int w = 0; };

    explicit Graph(int n = 0) { resize(n); }
    void resize(int n) { adj_.clear(); for (int i = 0; i < n; ++i) adj_.push_back(LinkedList<Edge>()); }
    int vertices() const { return adj_.size(); }
    void addEdge(int u, int v, int w = 1) { adj_[u].push_back(Edge{v, w}); ++e_; }
    int edges() const { return e_; }
    const LinkedList<Edge>& out(int u) const { return adj_[u]; }

    SeqList<int> inDegrees() const {
        SeqList<int> in; for (int i = 0; i < vertices(); ++i) in.push_back(0);
        for (int u = 0; u < vertices(); ++u) adj_[u].forEach([&](const Edge& e) { ++in[e.to]; });
        return in;
    }

    // 拓扑排序 with a stack: output an in-degree-0 vertex, delete its arcs, repeat.
    // Returns false if a cycle (回路) remains.
    bool topoSort(SeqList<int>& order) const {
        SeqList<int> in = inDegrees();
        LinkedStack<int> st;
        for (int v = 0; v < vertices(); ++v) if (in[v] == 0) st.push(v);
        order.clear();
        while (!st.empty()) {
            int u = st.pop(); order.push_back(u);
            adj_[u].forEach([&](const Edge& e) { if (--in[e.to] == 0) st.push(e.to); });
        }
        return order.size() == vertices();
    }

    // 关键路径 on an AOE net (edge weight = activity duration).
    // ve forward with max, vl backward with min, critical arc when e == l.
    struct CriticalPath {
        bool ok = false;
        int length = 0;
        SeqList<int> ve, vl;
        SeqList<int> critU, critV;   // critical activities <u, v>
    };
    CriticalPath criticalPath() const {
        CriticalPath cp; SeqList<int> order;
        if (!topoSort(order)) return cp;
        int n = vertices();
        for (int i = 0; i < n; ++i) { cp.ve.push_back(0); cp.vl.push_back(0); }
        for (int k = 0; k < n; ++k) {
            int u = order[k];
            adj_[u].forEach([&](const Edge& e) { if (cp.ve[u] + e.w > cp.ve[e.to]) cp.ve[e.to] = cp.ve[u] + e.w; });
        }
        for (int i = 0; i < n; ++i) if (cp.ve[i] > cp.length) cp.length = cp.ve[i];
        for (int i = 0; i < n; ++i) cp.vl[i] = cp.length;
        for (int k = n - 1; k >= 0; --k) {
            int u = order[k];
            adj_[u].forEach([&](const Edge& e) { if (cp.vl[e.to] - e.w < cp.vl[u]) cp.vl[u] = cp.vl[e.to] - e.w; });
        }
        for (int u = 0; u < n; ++u)
            adj_[u].forEach([&](const Edge& e) { if (cp.ve[u] == cp.vl[e.to] - e.w) { cp.critU.push_back(u); cp.critV.push_back(e.to); } });
        cp.ok = true;
        return cp;
    }

    // 广度优先 BFS from s with the circular queue. Returns vertices in visit order.
    SeqList<int> bfs(int s) const {
        SeqList<int> res; SeqList<bool> vis;
        for (int i = 0; i < vertices(); ++i) vis.push_back(false);
        CircularQueue<int> q(8);
        vis[s] = true; q.enqueue(s);
        while (!q.empty()) {
            int u = q.dequeue(); res.push_back(u);
            adj_[u].forEach([&](const Edge& e) { if (!vis[e.to]) { vis[e.to] = true; q.enqueue(e.to); } });
        }
        return res;
    }

private:
    SeqList<LinkedList<Edge>> adj_;
    int e_ = 0;
};

}  // namespace ds
