// 排序 (Chapter 10). All six sorts from the course, written as in the slides,
// counting key comparisons and record moves for the performance report.
//
//   sort        best        average     worst       space     stable
//   insertion   O(n)        O(n^2)      O(n^2)      O(1)      yes
//   shell       -           ~O(n^1.3)   O(n^2)      O(1)      no
//   bubble      O(n)        O(n^2)      O(n^2)      O(1)      yes
//   quick       O(n log n)  O(n log n)  O(n^2)      O(log n)  no
//   selection   O(n^2)      O(n^2)      O(n^2)      O(1)      no
//   heap        O(n log n)  O(n log n)  O(n log n)  O(1)      no
//
// less(a, b) means "a must come before b". Arrays are 0-based here.
#pragma once
#include <utility>

namespace ds {

struct SortStats { long long comparisons = 0, moves = 0; };

enum class SortAlgo { Insertion, Shell, Bubble, Quick, Selection, Heap };

inline const char* sortName(SortAlgo a) {
    switch (a) {
        case SortAlgo::Insertion: return "直接插入 insertion";
        case SortAlgo::Shell: return "希尔 shell";
        case SortAlgo::Bubble: return "冒泡 bubble";
        case SortAlgo::Quick: return "快速 quick";
        case SortAlgo::Selection: return "简单选择 selection";
        case SortAlgo::Heap: return "堆 heap";
    }
    return "?";
}
inline bool isStable(SortAlgo a) { return a == SortAlgo::Insertion || a == SortAlgo::Bubble; }

template <class T, class Less>
void insertionSort(T* r, int n, Less less, SortStats& st) {
    for (int i = 1; i < n; ++i) {
        ++st.comparisons;
        if (!less(r[i], r[i - 1])) continue;
        T x = std::move(r[i]); ++st.moves;                  // like r[0] = r[i] (监视哨)
        int j = i - 1;
        while (j >= 0) { ++st.comparisons; if (!less(x, r[j])) break; r[j + 1] = std::move(r[j]); ++st.moves; --j; }
        r[j + 1] = std::move(x); ++st.moves;
    }
}

// 增量序列: Shell's own d1 = n/2, d(k+1) = d(k)/2, ..., 1 (last gap must be 1).
template <class T, class Less>
void shellSort(T* r, int n, Less less, SortStats& st) {
    for (int d = n / 2; d >= 1; d /= 2)
        for (int i = d; i < n; ++i) {
            ++st.comparisons;
            if (!less(r[i], r[i - d])) continue;
            T x = std::move(r[i]); ++st.moves;
            int j = i - d;
            while (j >= 0) { ++st.comparisons; if (!less(x, r[j])) break; r[j + d] = std::move(r[j]); ++st.moves; j -= d; }
            r[j + d] = std::move(x); ++st.moves;
        }
}

// Stops early when a pass makes no swaps; the last swap position bounds the next pass.
template <class T, class Less>
void bubbleSort(T* r, int n, Less less, SortStats& st) {
    int bound = n - 1;
    while (bound > 0) {
        int last = 0;
        for (int j = 0; j < bound; ++j) {
            ++st.comparisons;
            if (less(r[j + 1], r[j])) { std::swap(r[j], r[j + 1]); st.moves += 3; last = j; }
        }
        bound = last;
    }
}

// 挖坑法 (hole method): pivot = first record; right finds a smaller key for the left hole,
// left finds a larger key for the right hole; the pivot drops in where they meet.
template <class T, class Less>
int quickPartition(T* r, int lo, int hi, Less less, SortStats& st) {
    T x = std::move(r[lo]); ++st.moves;
    int i = lo, j = hi;
    while (i < j) {
        while (i < j) { ++st.comparisons; if (less(r[j], x)) break; --j; }
        if (i < j) { r[i] = std::move(r[j]); ++st.moves; ++i; }
        while (i < j) { ++st.comparisons; if (less(x, r[i])) break; ++i; }
        if (i < j) { r[j] = std::move(r[i]); ++st.moves; --j; }
    }
    r[i] = std::move(x); ++st.moves;
    return i;
}
template <class T, class Less>
void quickSort(T* r, int lo, int hi, Less less, SortStats& st) {
    while (lo < hi) {                                   // recurse on the smaller side: O(log n) stack
        int k = quickPartition(r, lo, hi, less, st);
        if (k - lo < hi - k) { quickSort(r, lo, k - 1, less, st); lo = k + 1; }
        else { quickSort(r, k + 1, hi, less, st); hi = k - 1; }
    }
}
template <class T, class Less>
void quickSort(T* r, int n, Less less, SortStats& st) { if (n > 1) quickSort(r, 0, n - 1, less, st); }

template <class T, class Less>
void selectionSort(T* r, int n, Less less, SortStats& st) {
    for (int i = 0; i < n - 1; ++i) {
        int m = i;
        for (int k = i + 1; k < n; ++k) { ++st.comparisons; if (less(r[k], r[m])) m = k; }
        if (m != i) { std::swap(r[i], r[m]); st.moves += 3; }
    }
}

// 堆排序 on a 0-based array: children of i are 2i+1 and 2i+2. Build from n/2-1 down to 0.
template <class T, class Less>
void heapSift(T* r, int k, int m, Less less, SortStats& st) {
    T x = std::move(r[k]); ++st.moves;
    int j = 2 * k + 1;
    while (j < m) {
        if (j + 1 < m) { ++st.comparisons; if (less(r[j], r[j + 1])) ++j; }
        ++st.comparisons;
        if (!less(x, r[j])) break;
        r[k] = std::move(r[j]); ++st.moves; k = j; j = 2 * k + 1;
    }
    r[k] = std::move(x); ++st.moves;
}
template <class T, class Less>
void heapSort(T* r, int n, Less less, SortStats& st) {
    for (int i = n / 2 - 1; i >= 0; --i) heapSift(r, i, n, less, st);
    for (int m = n - 1; m > 0; --m) { std::swap(r[0], r[m]); st.moves += 3; heapSift(r, 0, m, less, st); }
}

template <class T, class Less>
SortStats sortWith(SortAlgo a, T* r, int n, Less less) {
    SortStats st;
    switch (a) {
        case SortAlgo::Insertion: insertionSort(r, n, less, st); break;
        case SortAlgo::Shell: shellSort(r, n, less, st); break;
        case SortAlgo::Bubble: bubbleSort(r, n, less, st); break;
        case SortAlgo::Quick: quickSort(r, n, less, st); break;
        case SortAlgo::Selection: selectionSort(r, n, less, st); break;
        case SortAlgo::Heap: heapSort(r, n, less, st); break;
    }
    return st;
}

}  // namespace ds
