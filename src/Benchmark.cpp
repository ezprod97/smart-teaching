#include "Benchmark.h"

#include <chrono>
#include <random>
#include <stdexcept>

#include "ds/Sort.h"

namespace core {

static BenchRow timeSort(int algo, ds::SeqList<double>& v) {
    BenchRow r; r.algo = ds::sortName(ds::SortAlgo(algo)); r.n = v.size();
    auto t0 = std::chrono::steady_clock::now();
    ds::SortStats st = ds::sortWith(ds::SortAlgo(algo), v.data(), v.size(), [](double x, double y) { return x < y; });
    r.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    r.comparisons = st.comparisons; r.moves = st.moves;
    for (int i = 1; i < v.size(); ++i) if (v[i] < v[i - 1]) throw std::runtime_error("SORT ERROR");
    return r;
}

ds::SeqList<BenchRow> runBenchmarkRandom() {
    std::mt19937 rng(7);
    ds::SeqList<BenchRow> rows;
    for (int n : {80, 1000, 5000})
        for (int a = 0; a < 6; ++a) {
            ds::SeqList<double> v; for (int i = 0; i < n; ++i) v.push_back(std::uniform_real_distribution<double>(0, 100)(rng));
            rows.push_back(timeSort(a, v));
        }
    return rows;
}

ds::SeqList<BenchRow> runBenchmarkSorted() {
    ds::SeqList<BenchRow> rows;
    for (int a : {0, 3}) {
        ds::SeqList<double> v; for (int i = 0; i < 2000; ++i) v.push_back(i);
        rows.push_back(timeSort(a, v));
    }
    return rows;
}

}  // namespace core
