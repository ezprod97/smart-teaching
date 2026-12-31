// 查找 (Chapter 9) helpers: 折半查找 on a sorted array, plus the string tools
// used by fuzzy search (UTF-8 aware, so Chinese names count one character each).
#pragma once
#include <string>
#include "SeqList.h"

namespace ds {

// 折半查找: requires sorted, sequential storage. Returns index or -1.
// keyOf(a[i]) must be ascending. ASL ≈ log2(n+1) - 1; max comparisons ⌊log2 n⌋ + 1.
template <class T, class K, class KeyOf>
int binarySearch(const T* a, int n, const K& key, KeyOf keyOf, int* comparisons = nullptr) {
    int low = 0, high = n - 1, c = 0;
    while (low <= high) {
        int mid = (low + high) / 2; ++c;
        const K& k = keyOf(a[mid]);
        if (key == k) { if (comparisons) *comparisons = c; return mid; }
        if (key < k) high = mid - 1; else low = mid + 1;
    }
    if (comparisons) *comparisons = c;
    return -1;
}

// Decode UTF-8 into code points (one per Chinese character).
inline SeqList<unsigned> utf8Chars(const std::string& s) {
    SeqList<unsigned> out;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = s[i];
        int len = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;
        unsigned cp = len == 1 ? c : len == 2 ? (c & 0x1F) : len == 3 ? (c & 0x0F) : (c & 0x07);
        for (int k = 1; k < len && i + k < s.size(); ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
        if (cp >= 'A' && cp <= 'Z') cp += 32;              // case-insensitive for Latin letters
        out.push_back(cp); i += len;
    }
    return out;
}

inline std::string toLowerAscii(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c = char(c + 32); return s; }
inline bool containsCI(const std::string& text, const std::string& pat) { return toLowerAscii(text).find(toLowerAscii(pat)) != std::string::npos; }

// Edit distance (Levenshtein), two-row dynamic programming, O(|a|·|b|).
inline int editDistance(const SeqList<unsigned>& a, const SeqList<unsigned>& b) {
    int n = a.size(), m = b.size();
    SeqList<int> prev, cur;
    for (int j = 0; j <= m; ++j) { prev.push_back(j); cur.push_back(0); }
    for (int i = 1; i <= n; ++i) {
        cur[0] = i;
        for (int j = 1; j <= m; ++j) {
            int sub = prev[j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1), del = prev[j] + 1, ins = cur[j - 1] + 1;
            cur[j] = sub < del ? (sub < ins ? sub : ins) : (del < ins ? del : ins);
        }
        for (int j = 0; j <= m; ++j) prev[j] = cur[j];
    }
    return prev[m];
}

// Smallest edit distance between pat and any same-length window of text: lets
// "张伟" match "张伟明" (distance 0) and "张为" match "张伟" (distance 1).
inline int fuzzyDistance(const std::string& text, const std::string& pat) {
    SeqList<unsigned> t = utf8Chars(text), p = utf8Chars(pat);
    if (p.size() == 0) return 0;
    if (t.size() <= p.size()) return editDistance(t, p);
    int best = 1 << 30;
    for (int s = 0; s + p.size() <= t.size(); ++s) {
        SeqList<unsigned> w;
        for (int k = 0; k < p.size(); ++k) w.push_back(t[s + k]);
        int d = editDistance(w, p);
        if (d < best) best = d;
        if (best == 0) break;
    }
    return best;
}

}  // namespace ds
