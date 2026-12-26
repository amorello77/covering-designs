// fastprune: delete single blocks that no m-set depends on from a design C(v,k,t,m). Use m = t for a covering design.
//
// One byte per m-set counts the blocks that cover it (at least t common points), stopping at 255. A block can go when all its
// m-sets have a count of 2 or more. Several random deletion orders are tried and the best one is kept.
//
// build: g++ -O3 -march=native -std=c++17 -w -o fastprune fastprune.cpp
// usage: ./fastprune v k t m design.txt out.txt [orders=40] [seconds=20]
// input: one block per line, points 1..v. The output file is written only if the design got smaller.
// limits: v <= 63, one byte of memory per m-set.
#include <bits/stdc++.h>
#include <sys/mman.h>
using namespace std;
typedef uint64_t u64;
typedef uint8_t u8;
static u64 C[72][24];
static int v, k, t, m;
static u8* cnt;
template <class F>
static bool ext(const int* S, int s, int r, const int* O, int no,
                F&& f) {  // all sets S + r points of O, as ranks; stops when f returns false
  if (r == 0) {
    u64 q = 0;
    for (int i = 0; i < s; i++) q += C[S[i]][i + 1];
    return f(q);
  }
  if (r == 1) {
    u64 lo = 0, hi = 0;
    for (int i = 0; i < s; i++) hi += C[S[i]][i + 2];
    int j = 0;
    for (int a = 0; a < no; a++) {
      int o = O[a];
      while (j < s && S[j] < o) {
        lo += C[S[j]][j + 1];
        hi -= C[S[j]][j + 2];
        j++;
      }
      if (!f(lo + hi + C[o][j + 1])) return false;
    }
    return true;
  }
  int Z[24];
  for (int a = r - 1; a < no; a++) {
    int o = O[a], j = 0;
    while (j < s && S[j] < o) {
      Z[j] = S[j];
      j++;
    }
    Z[j] = o;
    for (int i = j; i < s; i++) Z[i + 1] = S[i];
    if (!ext(Z, s + 1, r - 1, O, a, f)) return false;
  }
  return true;
}
static vector<vector<int>> subs;
template <class F>
static bool hits(u64 b, F&& f) {
  int P[72], O[72], a = 0, no = 0;
  for (int i = 0; i < v; i++)
    if (b >> i & 1)
      P[a++] = i;
    else
      O[no++] = i;
  for (auto& s : subs) {
    int j = s.size();
    if (m - j > no) continue;
    int S[24];
    for (int i = 0; i < j; i++) S[i] = P[s[i]];
    if (!ext(S, j, m - j, O, no, f)) return false;
  }
  return true;
}
int main(int c, char** a) {
  v = atoi(a[1]);
  k = atoi(a[2]);
  t = atoi(a[3]);
  m = atoi(a[4]);
  int orders = c > 7 ? atoi(a[7]) : 40;
  double lim = c > 8 ? atof(a[8]) : 20;
  for (int n = 0; n < 72; n++) {
    C[n][0] = 1;
    for (int j = 1; j < 24; j++) C[n][j] = n ? C[n - 1][j - 1] + C[n - 1][j] : 0;
  }
  for (int j = t; j <= min(k, m); j++) {
    vector<int> e(j);
    iota(e.begin(), e.end(), 0);
    while (1) {
      subs.push_back(e);
      int i = j - 1;
      while (i >= 0 && e[i] == k - j + i) i--;
      if (i < 0) break;
      e[i]++;
      for (int q = i + 1; q < j; q++) e[q] = e[q - 1] + 1;
    }
  }
  vector<u64> B;
  ifstream in(a[5]);
  string l;
  while (getline(in, l)) {
    stringstream s(l);
    int x;
    u64 b = 0;
    while (s >> x) b |= 1ull << (x - 1);
    if (b) B.push_back(b);
  }
  u64 M = C[v][m];
  cnt = (u8*)mmap(0, M, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (cnt == MAP_FAILED) {
    puts("no memory");
    return 2;
  }
  madvise(cnt, M, MADV_HUGEPAGE);
  const int W = 32;
  u64 buf[W];
  int w = 0;
  for (u64 b : B)
    hits(b, [&](u64 r) {
      __builtin_prefetch(cnt + r, 1);
      u64 o = buf[w];
      buf[w] = r + 1;
      w = (w + 1) % W;
      if (o) {
        u8& z = cnt[o - 1];
        z += z < 255;
      }
      return true;
    });
  for (u64 o : buf)
    if (o) {
      u8& z = cnt[o - 1];
      z += z < 255;
    }
  u64 un = 0;
  for (u64 i = 0; i < M; i++) un += !cnt[i];
  if (un) {
    printf("start leaves %llu uncovered\n", (unsigned long long)un);
    return 3;
  }
  auto free_ = [&](u64 b) { return hits(b, [&](u64 r) { return cnt[r] > 1; }); };
  vector<int> R;
  for (size_t i = 0; i < B.size(); i++)
    if (free_(B[i])) R.push_back(i);
  vector<int> best;
  mt19937 g(9);
  auto t0 = chrono::steady_clock::now();
  int o = 0;
  for (; o < orders && R.size(); o++) {
    if (o) shuffle(R.begin(), R.end(), g);
    vector<int> D;
    for (int i : R)
      if (free_(B[i])) {
        D.push_back(i);
        hits(B[i], [&](u64 r) {
          cnt[r] -= cnt[r] < 255;
          return true;
        });
      }
    for (int i : D)
      hits(B[i], [&](u64 r) {
        cnt[r] += cnt[r] < 255;
        return true;
      });
    if (D.size() > best.size()) best = D;
    if (best.size() == R.size() || chrono::duration<double>(chrono::steady_clock::now() - t0).count() > lim) {
      o++;
      break;
    }
  }
  if (best.size()) {
    set<int> S(best.begin(), best.end());
    FILE* f = fopen(a[6], "w");
    for (size_t i = 0; i < B.size(); i++)
      if (!S.count(i)) {
        u64 b = B[i];
        bool q = 0;
        while (b) {
          fprintf(f, q ? " %d" : "%d", __builtin_ctzll(b) + 1);
          q = 1;
          b &= b - 1;
        }
        fputc('\n', f);
      }
    fclose(f);
  }
  printf("start %zu unneeded %zu deleted %zu now %zu orders %d\n", B.size(), R.size(), best.size(), B.size() - best.size(),
         o);
}
