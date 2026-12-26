// Exact check of a word list on three groups F2^m, in terms of normal spaces (Lemma 2 of the paper).
// g++ -O3 -march=native -fopenmp -o check_rows check_rows.cpp ; ./check_rows m t words.txt
// For all (s1,s2,s3) with sum t and s_i <= m+1, and all normal spaces N_i of dimension m+1-s_i (s_i = 0: group
// not used by the points), some word must have all its normals in the N_i and use every group with s_i > 0.
#include <bits/stdc++.h>
using namespace std;
typedef unsigned long long U;
int main(int c, char** v) {
    if (c != 4) { puts("usage: check_rows m t words.txt   (m <= 6)"); return 2; }
    int m = atoi(v[1]), t = atoi(v[2]), q = 1 << m;
    vector<array<U, 3>> W; vector<array<bool, 3>> used;       // normals as bitmask, used group or not
    ifstream f(v[3]); string s;
    while (f >> s) {
        array<U, 3> w; array<bool, 3> u;
        for (int g = 0; g < 3; g++) {
            if (g) f >> s;
            w[g] = 0; u[g] = s != "-";
            if (s != "-" && s != "F") { stringstream z(s); string x; while (getline(z, x, ',')) w[g] |= 1ULL << stoi(x); }
        }
        W.push_back(w); used.push_back(u);
    }
    vector<vector<U>> S(m + 1);                                // all subspaces by dimension
    set<U> cur = {1};
    for (int d = 0; d <= m; d++) {
        S[d].assign(cur.begin(), cur.end());
        set<U> nx;
        for (U a : cur) for (int x = 1; x < q; x++) if (!(a >> x & 1)) {
            U b = a; for (int y = 0; y < q; y++) if (a >> y & 1) b |= 1ULL << (x ^ y);
            nx.insert(b);
        }
        cur = nx;
    }
    long long rows = 0, missed = 0; vector<U> any = {~0ULL};
    for (int a = 0; a <= m + 1; a++) for (int b = 0; b <= m + 1; b++) {
        int e = t - a - b; if (e < 0 || e > m + 1) continue;
        auto& A = a ? S[m + 1 - a] : any; auto& B = b ? S[m + 1 - b] : any; auto& C = e ? S[m + 1 - e] : any;
        int L = (C.size() + 63) / 64; map<U, int> id; vector<vector<U>> bits; vector<array<U, 2>> w; vector<int> k;
        for (size_t i = 0; i < W.size(); i++) {
            if ((a && !used[i][0]) || (b && !used[i][1]) || (e && !used[i][2])) continue;
            U z = e ? W[i][2] : 0;
            if (!id.count(z)) {
                id[z] = bits.size(); bits.emplace_back(L, 0);
                for (size_t x = 0; x < C.size(); x++) if (!(z & ~C[x])) bits.back()[x / 64] |= 1ULL << (x % 64);
            }
            w.push_back({a ? W[i][0] : 0, b ? W[i][1] : 0}); k.push_back(id[z]);
        }
        long long bad = 0;
        #pragma omp parallel for reduction(+ : bad) schedule(dynamic)
        for (size_t x = 0; x < A.size(); x++) {
            vector<int> l; vector<U> o(L), ys; 
            for (size_t i = 0; i < w.size(); i++) if (!(w[i][0] & ~A[x])) l.push_back(i);
            for (U y : B) {
                fill(o.begin(), o.end(), 0);
                for (int i : l) if (!(w[i][1] & ~y)) { U* p = bits[k[i]].data(); for (int g = 0; g < L; g++) o[g] |= p[g]; }
                long long n = 0; for (U g : o) n += __builtin_popcountll(g);
                bad += (long long)C.size() - n;
            }
        }
        rows += (long long)A.size() * B.size() * C.size(); missed += bad;
    }
    printf("m=%d t=%d words=%zu rows=%lld missed=%lld\n", m, t, W.size(), rows, missed);
    return missed != 0;
}
