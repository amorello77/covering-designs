// check_rows: test the three-group construction on every "row", without writing out its blocks.
//
// A row is one linear subspace for each group (or nothing), spanned by the differences of the points of a t-set. The words cover
// every t-set exactly when every row with ranks adding up to t lies inside some word.
//
// build: g++ -O3 -march=native -fopenmp -std=c++17 -o check_rows check_rows.cpp
// usage: ./check_rows m t words.txt      (words.txt comes from generate.py, m <= 6)
#include <bits/stdc++.h>
using namespace std;
typedef unsigned long long U;
int main(int c, char** v) {
  int m = atoi(v[1]), t = atoi(v[2]);
  int q = 1 << m;
  ifstream f(v[3]);
  vector<array<U, 3>> W;
  U a, b, d, e;
  while (f >> a >> b >> d >> e) W.push_back({a, b, d});
  vector<vector<U>> S(m + 1);
  {
    set<U> cur = {1};
    for (int i = 0; i <= m; i++) {
      S[i].assign(cur.begin(), cur.end());
      set<U> nx;
      for (U s : cur)
        for (int x = 1; x < q; x++)
          if (!(s >> x & 1)) {
            U r = s;
            for (int y = 0; y < q; y++)
              if (s >> y & 1) r |= 1ULL << (x ^ y);
            nx.insert(r);
          }
      cur = nx;
    }
  }
  map<U, int> id;
  vector<U> us;
  vector<int> w3;
  for (auto& w : W) {
    if (!id.count(w[2])) {
      id[w[2]] = us.size();
      us.push_back(w[2]);
    }
    w3.push_back(id[w[2]]);
  }
  long long tot = 0, bad = 0;
  int n = W.size();
  for (int i = 0; i <= m + 1; i++)
    for (int j = 0; j <= m + 1; j++) {
      int k = t - i - j;
      if (k < 0 || k > m + 1) continue;

      vector<U> Z = {0};
      auto& A = i ? S[i - 1] : Z;
      auto& B = j ? S[j - 1] : Z;
      auto& C = k ? S[k - 1] : Z;
      int L = (C.size() + 63) / 64;
      vector<vector<U>> bs(us.size(), vector<U>(L, 0));
      for (size_t u = 0; u < us.size(); u++)
        for (size_t z = 0; z < C.size(); z++)
          if ((C[z] & us[u]) == C[z]) bs[u][z / 64] |= 1ULL << (z % 64);
      long long mb = 0;
#pragma omp parallel for reduction(+ : mb) schedule(dynamic)
      for (size_t x = 0; x < A.size(); x++) {
        vector<int> l;
        for (int w = 0; w < n; w++)
          if ((A[x] & W[w][0]) == A[x]) l.push_back(w);
        vector<U> o(L);
        for (U y : B) {
          fill(o.begin(), o.end(), 0);
          for (int w : l)
            if ((y & W[w][1]) == y) {
              U* p = bs[w3[w]].data();
              for (int g = 0; g < L; g++) o[g] |= p[g];
            }
          long long cv = 0;
          for (U g : o) cv += __builtin_popcountll(g);
          mb += C.size() - cv;
        }
      }
      tot += (long long)A.size() * B.size() * C.size();
      bad += mb;
      printf("  s=(%d,%d,%d) missed %lld of %lld\n", i, j, k, mb, (long long)A.size() * B.size() * C.size());
      fflush(stdout);
    }
  printf("m=%d t=%d words %d rows %lld uncovered %lld\n", m, t, n, tot, bad);
}
