// merge_search: shrink a covering design C(v,k,t) while keeping it complete at every step.
//
// A t-set is "unique" to a block if no other block covers it. A block's core is the set of points used by its unique t-sets.
// The other points of the block are free: they can be changed without uncovering anything.
//
// Three moves:
//   1. walk    replace one free point of a block, accepted by annealing on sum over blocks of (number of unique t-sets)^ALPHA.
//              With a small ALPHA this empties weak blocks into strong ones. DP is the share of moves aimed at a weak block.
//   2. merge   two blocks become one when the points they both need (including t-sets covered only by those two) fit in k points.
//   3. absorb  delete a weak block and spread its unique t-sets over the free points of several other blocks (m blocks become
//   m-1).
//
// build: g++ -O3 -march=native -std=c++17 -w -o merge_search merge_search.cpp
// usage: ./merge_search v k t start.txt seconds seed T ALPHA outdir DP TS SM AF AS
//        settings used in round 3: T=0.1 ALPHA=0.1 DP=0.75 TS=6 SM=100 AF=0.6 AS=200
//        TS = weak-block tournament size, SM = partners sampled per aimed move, AF = share of time spent on absorb, AS = absorb
//        tournament size
// input: one block per line, points 1..v. Output: outdir/v_k_t.txt, written only if smaller than the start.
// limits: v <= 128, fewer than 2^20 blocks, 4 bytes of memory per t-set.
#include <bits/stdc++.h>
#include <sys/mman.h>
using namespace std;
typedef uint64_t u64;
typedef uint32_t u32;
typedef unsigned __int128 M;
static int v, k, t, N;
static u64 C[130][12];
static u32* S; /* cnt<<20 | xor ids */
static const u32 IDM = (1u << 20) - 1;
struct Blk {
  M m;
  uint8_t e[32];
};
static vector<Blk> B;
static vector<M> core;
static vector<int> crit;
static vector<array<int, 100>> L;
static vector<char> alive;
struct It {
  u32 r;
  u32 pad;
  u64 el;
};
static vector<It> buf, buf2;
static u64 s0;
static inline u64 rn() {
  s0 ^= s0 << 13;
  s0 ^= s0 >> 7;
  s0 ^= s0 << 17;
  return s0;
}
static inline unsigned rnd(unsigned n) { return ((rn() >> 32) * n) >> 32; }
static inline double ru() { return (rn() >> 11) * (1.0 / 9007199254740992.0); }
static inline int pc(M x) { return __builtin_popcountll((u64)x) + __builtin_popcountll((u64)(x >> 64)); }
static inline int lowb(M x) { return (u64)x ? __builtin_ctzll((u64)x) : 64 + __builtin_ctzll((u64)(x >> 64)); }
static double now() { return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count(); }
static uint8_t o_[40];
static int bb, xx, no_;
static It* wp;
static void recx(int j, int hi, u64 rk, u64 el, bool seen) {  // j elements still to pick from o_[0..hi)
  if (j == 0) {
    wp->r = rk + (seen ? 0 : C[xx][1]);
    wp->el = el;
    wp++;
    return;
  }
  if (j == 1) {
    for (int a = 0; a < hi; a++) {
      u64 r;
      if (a < bb)
        r = rk + (seen ? 0 : C[xx][2]) + C[o_[a]][1];
      else
        r = rk + C[o_[a]][2] + C[xx][1];
      wp->r = r;
      wp->el = el << 8 | o_[a];
      wp++;
    }
    return;
  }
  for (int a = j - 1; a < hi; a++) {
    if (a < bb)
      recx(j - 1, a, rk + (seen ? 0 : C[xx][j + 1]) + C[o_[a]][j], el << 8 | o_[a], true);
    else
      recx(j - 1, a, rk + C[o_[a]][j + 1], el << 8 | o_[a], false);
  }
}
// all t-sets made of x and t-1 points of mask m (x not in m)
static int enumx(M m, int x, vector<It>& b) {
  no_ = 0;
  while (m) {
    int e = lowb(m);
    m &= m - 1;
    o_[no_++] = e;
  }
  bb = 0;
  while (bb < no_ && o_[bb] < x) bb++;
  xx = x;
  wp = b.data();
  recx(t - 1, no_, 0, (u64)x, false);
  return wp - b.data();
}
static void reca(const uint8_t* e, int j, int hi, u64 rk, u64 el) {
  if (j == 0) {
    wp->r = rk;
    wp->el = el;
    wp++;
    return;
  }
  for (int a = j - 1; a < hi; a++) reca(e, j - 1, a, rk + C[e[a]][j], el << 8 | e[a]);
}
static int enuma(M m, vector<It>& b) {
  uint8_t e[40];
  int n = 0;
  while (m) {
    int q = lowb(m);
    m &= m - 1;
    e[n++] = q;
  }
  wp = b.data();
  if (n >= t) reca(e, t, n, 0, 0);
  return wp - b.data();
}
static vector<double> F;
static vector<int> tl, oldc;
static vector<int> stamp;
static int stc = 0;
static vector<int> shr;  // blocks whose core shrank
static inline void own(u64 el, int o, int s) {
  crit[o] += s;
  auto& l = L[o];
  if (s > 0) {
    for (int j = 0; j < t; j++, el >>= 8) {
      int x = el & 255;
      if (l[x]++ == 0) core[o] |= (M)1 << x;
    }
  } else {
    bool q = false;
    for (int j = 0; j < t; j++, el >>= 8) {
      int x = el & 255;
      if (--l[x] == 0) {
        core[o] &= ~((M)1 << x);
        q = true;
      }
    }
    if (q) shr.push_back(o);
  }
}
static inline void inc(u32 r, u64 el, int id) {
  u32& s = S[r];
  u32 c = s >> 20;
  if (c == 0)
    own(el, id, 1);
  else if (c == 1)
    own(el, s & IDM, -1);
  s = (s + (1u << 20)) ^ id;
}
static inline void dec(u32 r, u64 el, int id) {
  u32& s = S[r];
  s = (s - (1u << 20)) ^ id;
  u32 c = s >> 20;
  if (c == 0)
    own(el, id, -1);
  else if (c == 1)
    own(el, s & IDM, 1);
}
template <class G>
static inline void each(vector<It>& b, int n, G g) {
  for (int i = 0; i < n; i++) {
    if (i + 24 < n) __builtin_prefetch(&S[b[i + 24].r], 1);
    g(b[i].r, b[i].el);
  }
}
static vector<int> flex, fps;
static void fadd(int i) {
  if (fps[i] < 0) {
    fps[i] = flex.size();
    flex.push_back(i);
  }
}
static void fdel(int i) {
  int p = fps[i];
  if (p >= 0) {
    int l = flex.back();
    flex[p] = l;
    fps[l] = p;
    flex.pop_back();
    fps[i] = -1;
  }
}
static void setb(Blk& b, M m) {
  b.m = m;
  int c = 0;
  while (m) {
    b.e[c++] = lowb(m);
    m &= m - 1;
  }
}
static void addB(int i, M m) {
  setb(B[i], m);
  int n = enuma(m, buf);
  each(buf, n, [&](u32 r, u64 e) { inc(r, e, i); });
}
static void remB(int i) {
  int n = enuma(B[i].m, buf);
  each(buf, n, [&](u32 r, u64 e) { dec(r, e, i); });
}
static int alivecnt;
static string outd;
static long moves = 0, acc = 0, merges = 0;
static double t0;
static double DP = 0, AF = 0;
static int AS = 200;
static int TS = 6, SM = 64;
static void save() {
  char f[300];
  sprintf(f, "%s/%d_%d_%d.txt", outd.c_str(), v, k, t);
  string tm = string(f) + ".tmp";
  FILE* o = fopen(tm.c_str(), "w");
  for (int i = 0; i < N; i++)
    if (alive[i])
      for (int j = 0; j < k; j++) fprintf(o, "%d%c", B[i].e[j] + 1, j == k - 1 ? '\n' : ' ');
  fclose(o);
  rename(tm.c_str(), f);
}
static M needp(int i, int j) {
  M c = core[i] | core[j];
  M x = B[i].m & B[j].m;
  if (pc(x) >= t && (x & ~c)) {
    int n = enuma(x, buf2);
    for (int q = 0; q < n; q++)
      if ((S[buf2[q].r] >> 20) == 2) {
        u64 e = buf2[q].el;
        for (int z = 0; z < t; z++, e >>= 8) c |= (M)1 << (e & 255);
      }
  }
  return c;
}
static bool domerge(int i, int j, M c) {  // replace i,j by one block containing c
  M u = (B[i].m | B[j].m) & ~c;
  while (pc(c) < k) {
    if (!u) {
      int y = rnd(v);
      c |= (M)1 << y;
      continue;
    }
    int r = rnd(pc(u));
    M z = u;
    while (r--) z &= z - 1;
    int y = lowb(z);
    c |= (M)1 << y;
    u &= ~((M)1 << y);
  }
  // add first under id i's slot to avoid holes: remove both, then add
  remB(i);
  remB(j);
  alive[j] = 0;
  fdel(j);
  alivecnt--;
  addB(i, c);
  merges++;
  return true;
}
static int trymerge(int i) {  // look for partner; choose the one with least waste, random ties
  if (!alive[i]) return 0;
  if (crit[i] == 0) {
    remB(i);
    alive[i] = 0;
    fdel(i);
    alivecnt--;
    merges++;
    return 1;
  }
  int ci = pc(core[i]);
  if (ci >= k) return 0;
  M a = core[i];
  int bj = -1, bs = 1e9;
  M bc = 0;
  for (int j : flex)
    if (j != i && pc(a | core[j]) <= k) {
      M c = needp(i, j);
      int s = pc(c);
      if (s <= k) {
        int sc = -pc(core[j]) * 4 + rnd(4);
        if (sc < bs) bs = sc, bj = j, bc = c;
      }
    }
  if (bj < 0) return 0;
  domerge(i, bj, bc);
  return 1;
}
static void refresh() {  // process blocks whose core shrank / changed
  static vector<int> w;
  while (!shr.empty()) {
    w.swap(shr);
    shr.clear();
    sort(w.begin(), w.end());
    w.erase(unique(w.begin(), w.end()), w.end());
    for (int i : w)
      if (alive[i]) {
        if (pc(core[i]) < k)
          fadd(i);
        else
          fdel(i);
      }
    for (int i : w)
      if (alive[i] && fps[i] >= 0) {
        while (trymerge(i)) {
          if (!alive[i]) break;
        }
      }
    w.clear();
  }
}

static long absTry = 0, absOk = 0, absGain = 0;
static double absT = 0;
struct UT {
  u32 r;
  M m;
};
static vector<UT> U;
static int evalh(int j, M& P) {
  M c = core[j];
  int f = k - pc(c);
  P = 0;
  if (f <= 0) return 0;
  static vector<M> R;
  R.clear();
  for (auto& u : U) {
    M q = u.m & ~c;
    if (pc(q) <= f) R.push_back(q);
  }
  if (R.empty()) return 0;
  int got = 0;
  for (int step = 0; step < 4; step++) {
    int bc = got;
    M bp = P;
    int nc = min((int)R.size(), 24);
    for (int a = 0; a < nc; a++) {
      M q = P | R[nc == (int)R.size() ? a : rnd(R.size())];
      if (pc(q) > f || q == P) continue;
      int c2 = 0;
      for (M z : R) c2 += !(z & ~q);
      if (c2 > bc) bc = c2, bp = q;
    }
    if (bc == got) break;
    got = bc;
    P = bp;
    if (pc(P) == f) break;
  }
  return got;
}
static void setfree(int j, M want) {  // make B[j] contain core|want by replacing free points
  M need = want & ~B[j].m;
  while (need) {
    int y = lowb(need);
    need &= need - 1;
    M fr = B[j].m & ~core[j] & ~want;
    if (!fr) return;
    int r = rnd(pc(fr));
    while (r--) fr &= fr - 1;
    int x = lowb(fr);
    M rest = B[j].m & ~((M)1 << x);
    int n1 = enumx(rest, x, buf);
    each(buf, n1, [&](u32 r, u64 e) { dec(r, e, j); });
    setb(B[j], rest | ((M)1 << y));
    int n2 = enumx(rest, y, buf);
    each(buf, n2, [&](u32 r, u64 e) { inc(r, e, j); });
  }
}
static int absorb(int l) {  // remove block l, spread its unique t-sets over free points of other blocks
  absTry++;
  double z = now();
  U.clear();
  int n = enuma(core[l], buf);
  for (int q = 0; q < n; q++)
    if ((S[buf[q].r] >> 20) == 1) {
      u64 e = buf[q].el;
      M m = 0;
      for (int j = 0; j < t; j++, e >>= 8) m |= (M)1 << (e & 255);
      U.push_back({buf[q].r, m});
    }
  int u0 = U.size();
  M old = B[l].m;
  M cl = core[l];
  remB(l);
  fdel(l);
  alive[l] = 0;
  shr.clear();
  static vector<pair<int, int>> h;
  h.clear();
  M P;
  for (int j : flex) {
    int f = k - pc(core[j]);
    if (f <= 0 || pc(core[j] & cl) + f < t) continue;
    int g = evalh(j, P);
    if (g) h.push_back({g, j});
  }
  make_heap(h.begin(), h.end());
  int uses = 0;
  while (!U.empty() && !h.empty()) {
    pop_heap(h.begin(), h.end());
    auto a = h.back();
    h.pop_back();
    int g = evalh(a.second, P);
    if (!g) continue;
    if (!h.empty() && g < h.front().first) {
      h.push_back({g, a.second});
      push_heap(h.begin(), h.end());
      continue;
    }
    setfree(a.second, core[a.second] | P);
    uses++;
    size_t w = 0;
    for (auto& u : U)
      if (!(S[u.r] >> 20)) U[w++] = u;
    U.resize(w);
  }
  absGain += u0 - U.size();
  if (U.empty()) {
    alivecnt--;
    absOk++;
    if (uses > 1) merges += 1000000;
  } else {
    M c = 0;
    for (auto& u : U) c |= u.m;
    M o = old & ~c;
    while (pc(c) < k) {
      if (o) {
        int r = rnd(pc(o));
        M q = o;
        while (r--) q &= q - 1;
        int y = lowb(q);
        c |= (M)1 << y;
        o &= ~((M)1 << y);
      } else
        c |= (M)1 << rnd(v);
    }
    alive[l] = 1;
    addB(l, c);
    if (pc(core[l]) < k) fadd(l);
  }
  absT += now() - z;
  return U.empty();
}
int main(int ac, char** av) {
  v = atoi(av[1]);
  k = atoi(av[2]);
  t = atoi(av[3]);
  double T = atof(av[5]);
  s0 = atoll(av[6]) * 0x9E3779B97F4A7C15ULL + 99;
  for (int i = 0; i < 9; i++) rn();
  double TT = atof(av[7]), al = atof(av[8]);
  outd = av[9];
  if (ac > 10) DP = atof(av[10]);
  if (ac > 11) TS = atoi(av[11]);
  if (ac > 12) SM = atoi(av[12]);
  if (ac > 13) AF = atof(av[13]);
  if (ac > 14) AS = atoi(av[14]);
  for (int n = 0; n < 130; n++) {
    C[n][0] = 1;
    for (int j = 1; j < 12; j++) C[n][j] = n ? C[n - 1][j - 1] + C[n - 1][j] : 0;
  }
  ifstream f(av[4]);
  string ln;
  while (getline(f, ln)) {
    istringstream s(ln);
    int x;
    M m = 0;
    while (s >> x) m |= (M)1 << (x - 1);
    if (!m) continue;
    Blk b;
    setb(b, m);
    B.push_back(b);
  }
  N = B.size();
  if (N >= (1 << 20)) return 1;
  int N0 = N;
  alivecnt = N;
  size_t sz = C[v][t] * 4;
  S = (u32*)mmap(0, sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  madvise(S, sz, MADV_HUGEPAGE);
  buf.resize(C[k][t] + C[k][t - 1] + 8);
  buf2.resize(C[k][t] + 8);
  core.assign(N, 0);
  crit.assign(N, 0);
  L.assign(N, {});
  alive.assign(N, 1);
  fps.assign(N, -1);
  oldc.assign(N, 0);
  for (int i = 0; i < N; i++) {
    int n = enuma(B[i].m, buf);
    each(buf, n, [&](u32 r, u64) { S[r] = (S[r] + (1u << 20)) ^ i; });
  }
  for (int i = 0; i < N; i++) {
    int n = enuma(B[i].m, buf);
    each(buf, n, [&](u32 r, u64 e) {
      if ((S[r] >> 20) == 1) own(e, i, 1);
    });
  }
  u64 z = 0;
  for (u64 r = 0; r < C[v][t]; r++) z += !(S[r] >> 20);
  if (z) {
    printf("uncovered %lu\n", (unsigned long)z);
    return 1;
  }
  F.resize(C[k][t] + 2);
  for (size_t i = 0; i < F.size(); i++) F[i] = pow((double)i, al);
  for (int i = 0; i < N; i++)
    if (pc(core[i]) < k) fadd(i);
  t0 = now();
  int f0 = flex.size();
  // first pass: low degree first, random ties
  for (int pass = 0; pass < 4; pass++) {
    vector<int> ids = flex;
    vector<pair<double, int>> o;
    for (int i : ids) {
      int d = 0;
      for (int j : ids)
        if (j != i && pc(core[i] | core[j]) <= k) d++;
      if (d) o.push_back({d + ru() * 1.5, i});
    }
    sort(o.begin(), o.end());
    int bf = alivecnt;
    for (auto& p : o)
      if (alive[p.second] && fps[p.second] >= 0) trymerge(p.second);
    refresh();
    if (alivecnt == bf) break;
  }
  for (int i = 0; i < N; i++)
    if (alive[i]) {
      if (pc(core[i]) < k)
        fadd(i);
      else
        fdel(i);
    }
  int best = alivecnt;
  double tlast = now();
  if (best < N0) save();
  fprintf(stderr, "%d,%d,%d start %d flex %d greedy %d t %.1f\n", v, k, t, N0, f0, best, now() - t0);
  static vector<int> d;
  d.assign(N, 0);
  vector<int> tch;
  double rep = now();
  double tsave = now();
  while (now() - t0 < T && !flex.empty()) {
    moves++;
    if (AF > 0 && absT < AF * (now() - t0)) {
      int l = -1;
      for (int q = 0; q < AS; q++) {
        int c = rnd(N);
        if (!alive[c]) continue;
        if (l < 0 || crit[c] < crit[l]) l = c;
      }
      if (l >= 0) {
        absorb(l);
        refresh();
        if (alivecnt < best) {
          best = alivecnt;
          tlast = now();
          if (now() - tsave > 5) {
            save();
            tsave = now();
          }
        }
        if (flex.empty()) break;
      }
    }
    int i, x, y;
    if (DP > 0 && ru() < DP) {
      int l = -1;
      for (int q = 0; q < TS; q++) {
        int c = ru() < 0.7 ? flex[rnd(flex.size())] : rnd(N);
        if (!alive[c]) continue;
        if (l < 0 || crit[c] < crit[l]) l = c;
      }
      if (l < 0) continue;
      M cl = core[l];
      int bs = -1;
      i = -1;
      int fs = flex.size(), nq = min(fs, SM);
      int st = rnd(fs);
      for (int q = 0; q < nq; q++) {
        int j = flex[nq == fs ? q : rnd(fs)];
        if (j == l || !(cl & ~B[j].m) || !(B[j].m & ~core[j])) continue;
        int s = pc(B[j].m & cl) * 8 + rnd(8);
        if (s > bs) bs = s, i = j;
      }
      if (i < 0) continue;
      M ys = cl & ~B[i].m;
      int r = rnd(pc(ys));
      while (r--) ys &= ys - 1;
      y = lowb(ys);
      M fr = B[i].m & ~core[i];
      M f2 = fr & ~cl;
      if (f2) fr = f2;
      r = rnd(pc(fr));
      while (r--) fr &= fr - 1;
      x = lowb(fr);
    } else {
      i = flex[rnd(flex.size())];
      M fr = B[i].m & ~core[i];
      int nf = pc(fr);
      if (!nf) {
        fdel(i);
        continue;
      }
      int r = rnd(nf);
      while (r--) fr &= fr - 1;
      x = lowb(fr);
      do y = rnd(v);
      while (B[i].m >> y & 1);
    }
    M rest = B[i].m & ~((M)1 << x);
    tch.clear();
    int n1 = enumx(rest, x, buf);
    each(buf, n1, [&](u32 r, u64) {
      u32 s = S[r];
      if ((s >> 20) == 2) {
        int o = (s & IDM) ^ i;
        if (d[o]++ == 0) tch.push_back(o);
      }
    });
    int n2 = enumx(rest, y, buf2);
    each(buf2, n2, [&](u32 r, u64) {
      u32 s = S[r];
      if ((s >> 20) == 1) {
        int o = s & IDM;
        if (d[o] == 0) tch.push_back(o);
        d[o]--;
        if (d[o] == 0) d[o] = 0;
      }
    });
    double dF = 0;
    for (int o : tch)
      if (d[o]) {
        dF += F[crit[o] + d[o]] - F[crit[o]];
        d[o] = 0;
      }
    if (dF > 0 && (TT <= 0 || ru() >= exp(-dF / TT))) continue;
    acc++;
    each(buf, n1, [&](u32 r, u64 e) { dec(r, e, i); });
    setb(B[i], rest | ((M)1 << y));
    each(buf2, n2, [&](u32 r, u64 e) { inc(r, e, i); });
    for (int o : tch)
      if (alive[o] && pc(core[o]) == k) fdel(o);
    refresh();
    if (alivecnt < best) {
      best = alivecnt;
      tlast = now();
      if (now() - tsave > 5) {
        save();
        tsave = now();
      }
    }
    if (now() - rep > 30) {
      rep = now();
      if (getenv("VERB"))
        fprintf(stderr, "  %.0fs n %d flex %zu moves %ld acc %ld phi %.0f\n", now() - t0, alivecnt, flex.size(), moves, acc, [&] {
          double q = 0;
          for (int i = 0; i < N; i++)
            if (alive[i]) q += F[crit[i]];
          return q;
        }());
    }
  }
  for (u64 r = 0; r < C[v][t]; r++)
    if (!(S[r] >> 20)) {
      puts("INTERNAL HOLE");
      return 2;
    }
  for (int i = 0; i < N; i++)
    if (alive[i] && pc(B[i].m) != k) {
      puts("INTERNAL SIZE");
      return 3;
    }
  if (alivecnt < N0) save();
  printf(
      "%d %d %d start %d best %d moves %ld acc %ld flex %zu lastimp %.0f T %g a %g dp %g ts %d sm %d abs %g/%d try %ld ok %ld "
      "gain %ld multi %ld\n",
      v, k, t, N0, alivecnt, moves, acc, flex.size(), tlast - t0, TT, al, DP, TS, SM, AF, AS, absTry, absOk, absGain,
      merges / 1000000);
}
