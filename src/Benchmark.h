// Sorting benchmark (性能指标), shared by `--bench` and the web GUI.
#pragma once
#include "ds/SeqList.h"

namespace core {

struct BenchRow { const char* algo = ""; int n = 0; long long comparisons = 0, moves = 0; double ms = 0; };
ds::SeqList<BenchRow> runBenchmarkRandom();   // 6 algorithms x n = 80, 1000, 5000 on random keys
ds::SeqList<BenchRow> runBenchmarkSorted();   // already sorted input, n = 2000: insertion (best) and quick (worst)

}  // namespace core
