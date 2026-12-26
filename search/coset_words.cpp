// coset_words: build a covering design C(v,k,t) from "coset words".
//
// The v points form g groups of 2^n points, and each group is labelled by the vectors of F2^n. A word gives every group a
// linear subspace, or nothing. It stands for all blocks that take one coset of its subspace in each group, so a word with
// subspaces W1..Wg gives the product of 2^n/|Wi| blocks. A t-set lies in a block of the word when, in each group, the
// differences of its points lie in the subspace. So it is enough to cover "rows" (one subspace per group) by words. That is a
// weighted set cover, solved here by local search with row weights: remove the cheapest word, add the best word for a random
// uncovered row, and raise the weight of the rows that stay uncovered.
//
// build: g++ -O3 -march=native -std=c++17 -w -o coset_words coset_words.cpp
// usage: [ROT=1] [MUL=r] [FRB=1] ./coset_words g n k t seconds seed out.txt [largest word size in blocks]
//        ROT=1 keeps the word list unchanged when the groups are rotated. This helped a lot for t = 8.
//        MUL=r and FRB=1 add symmetries of the field with 2^n elements. They did not help us.
// output: one word per line, a bitmask of the subspace for each group (0 = nothing), then the number of blocks.
//         expand_words.py turns it into a design.
// limits: g <= 8, n <= 4. MXINC sets the largest number of row and word pairs kept in memory (40 million by default).
#include <bits/stdc++.h>
using namespace std;
typedef long long ll;
typedef double D;
int main(int c, char** v) {
  if (c < 8) {
    fprintf(stderr, "usage: coset_words g n k t seconds seed out.txt [largest word size]\n");
    return 1;
  }
  int g = atoi(v[1]), n = atoi(v[2]), k = atoi(v[3]), t = atoi(v[4]);
  D secs = atof(v[5]);
  unsigned seed = atoi(v[6]);
  string out = v[7];
  int maxc = c > 8 ? atoi(v[8]) : 1 << 30;
  int q = 1 << n;  // subspaces as bitmasks over vectors
  vector<int> sub, dim;
  {
    set<int> S;
    S.insert(1);
    vector<int> fr = {1};
    while (fr.size()) {
      vector<int> nx;
      for (int m : fr)
        for (int x = 1; x < q; x++)
          if (!(m >> x & 1)) {
            int r = m;
            for (int y = 0; y < q; y++)
              if (m >> y & 1) r |= 1 << (x ^ y);
            if (S.insert(r).second) nx.push_back(r);
          }
      fr = nx;
    }
    for (int m : S) {
      sub.push_back(m);
      dim.push_back(__builtin_ctz(__builtin_popcount(m)));
    }
  }
  int ns = sub.size();
  sub.push_back(0);
  dim.push_back(-1);
  int E = ns;                      // state E=empty
  vector<vector<int>> dn(ns + 1);  // states contained in symbol
  for (int w = 0; w <= ns; w++) {
    dn[w].push_back(E);
    if (w < ns)
      for (int e = 0; e < ns; e++)
        if ((sub[e] & sub[w]) == sub[e]) dn[w].push_back(e);
  }
  int B = ns + 1;
  ll tot = 1;
  for (int i = 0; i < g; i++) tot *= B;
  if (tot > 250000000LL) {
    fprintf(stderr, "too big table\n");
    return 2;
  }
  vector<int> id(tot, -1);
  vector<array<int, 8>> rows;
  {
    array<int, 8> a{};
    function<void(int, int, ll)> f = [&](int i, int w, ll x) {
      if (w > t) return;
      if (i == g) {
        if (w == t) {
          id[x] = rows.size();
          rows.push_back(a);
        }
        return;
      }
      for (int e = 0; e <= ns; e++) {
        a[i] = e;
        f(i + 1, w + dim[e] + 1, x * B + e);
      }
    };
    f(0, 0, 0);
  }
  int R = rows.size();
  vector<array<int, 8>> cols;
  vector<int> cost;
  vector<vector<int>> cov;
  {
    array<int, 8> a{};
    function<void(int, int, ll)> f = [&](int i, int s, ll co) {
      if (s > k || co > maxc) return;
      if (i == g) {
        if (s != k) return;
        cols.push_back(a);
        cost.push_back(co);
        return;
      }
      for (int e = 0; e <= ns; e++) {
        if (e < ns && dim[e] == 0) continue;
        a[i] = e;
        int z = e < ns ? 1 << dim[e] : 0;
        f(i + 1, s + z, co * (z ? q / z : 1));
      }
    };
    f(0, 0, 1);
  }
  ll INC = 0;
  ll MX = getenv("MXINC") ? atoll(getenv("MXINC")) : 40000000;
  if ((ll)rows.size() > 1500000 || cols.size() > 200000) {
    fprintf(stderr, "too big\n");
    return 2;
  }
  for (auto& a : cols) {
    vector<int> L;
    function<void(int, int, ll)> f = [&](int i, int w, ll x) {
      if (w > t) return;
      if (i == g) {
        if (w == t) L.push_back(id[x]);
        return;
      }
      for (int e : dn[a[i]]) f(i + 1, w + dim[e] + 1, x * B + e);
    };
    f(0, 0, 0);
    cov.push_back(L);
    INC += L.size();
    if (INC > MX) {
      fprintf(stderr, "too big\n");
      return 2;
    }
  }
  vector<array<int, 8>> allc;
  vector<int> ac;
  vector<vector<int>> mem;
  {  // symmetry quotient: MUL = order of field multiplier subgroup, ROT = 1 cyclic group rotation, FRB = 1 frobenius
    int MUL = getenv("MUL") ? atoi(getenv("MUL")) : 1, ROT = getenv("ROT") ? atoi(getenv("ROT")) : 0,
        FRB = getenv("FRB") ? atoi(getenv("FRB")) : 0;
    int M0 = cols.size();
    int poly = n == 3 ? 11 : n == 4 ? 19 : n == 2 ? 7 : 37;
    auto mulx = [&](int x) {
      x <<= 1;
      if (x & q) x ^= poly;
      return x;
    };
    vector<int> px(q);
    for (int x = 0; x < q; x++) px[x] = x;
    int e = (q - 1) / MUL;
    for (int i = 0; i < e; i++)
      for (int x = 0; x < q; x++) px[x] = mulx(px[x]);
    auto fm = [&](int a, int b) {
      int r = 0;
      while (b) {
        if (b & 1) r ^= a;
        a = mulx(a);
        b >>= 1;
      }
      return r;
    };
    vector<int> pf(q);
    for (int x = 0; x < q; x++) pf[x] = fm(x, x);
    map<int, int> is;
    for (int i = 0; i < ns; i++) is[sub[i]] = i;
    auto stp = [&](vector<int>& p) {
      vector<int> z(ns + 1, ns);
      for (int i = 0; i < ns; i++) {
        int m = 0;
        for (int x = 0; x < q; x++)
          if (sub[i] >> x & 1) m |= 1 << p[x];
        z[i] = is[m];
      }
      return z;
    };
    auto zx = stp(px), zf = stp(pf);
    vector<function<array<int, 8>(array<int, 8>)>> gen;
    if (MUL > 1)
      gen.push_back([&](array<int, 8> a) {
        for (int i = 0; i < g; i++) a[i] = zx[a[i]];
        return a;
      });
    if (FRB)
      gen.push_back([&](array<int, 8> a) {
        for (int i = 0; i < g; i++) a[i] = zf[a[i]];
        return a;
      });
    if (ROT)
      gen.push_back([&](array<int, 8> a) {
        array<int, 8> b = a;
        for (int i = 0; i < g; i++) b[i] = a[(i + 1) % g];
        return b;
      });
    if (gen.size()) {
      auto key = [&](array<int, 8>& a) {
        ll x = 0;
        for (int i = 0; i < g; i++) x = x * B + a[i];
        return x;
      };
      unordered_map<ll, int> cid;
      for (int j = 0; j < M0; j++)
        cid[key(cols[j])] = j;
      auto orb = [&](int N, function<int(int, int)> im) {
        vector<int> o(N, -1);
        int c = 0;
        for (int i = 0; i < N; i++)
          if (o[i] < 0) {
            vector<int> st = {i};
            o[i] = c;
            while (st.size()) {
              int x = st.back();
              st.pop_back();
              for (size_t h = 0; h < gen.size(); h++) {
                int y = im(x, h);
                if (o[y] < 0) o[y] = c, st.push_back(y);
              }
            }
            c++;
          }
        return o;
      };
      auto oc = orb(M0, [&](int j, int h) {
        auto b = gen[h](cols[j]);
        return cid[key(b)];
      });
      auto orw = orb(R, [&](int r, int h) {
        auto b = gen[h](rows[r]);
        return id[key(b)];
      });
      int nc = *max_element(oc.begin(), oc.end()) + 1, nr = *max_element(orw.begin(), orw.end()) + 1;
      mem.resize(nc);
      vector<int> c2(nc, 0);
      vector<vector<int>> v2(nc);
      vector<array<int, 8>> k2(nc);
      for (int j = 0; j < M0; j++) {
        mem[oc[j]].push_back(j);
        c2[oc[j]] += cost[j];
        k2[oc[j]] = cols[j];
        for (int r : cov[j]) v2[oc[j]].push_back(orw[r]);
      }
      for (auto& x : v2) {
        sort(x.begin(), x.end());
        x.erase(unique(x.begin(), x.end()), x.end());
      }
      allc = cols;
      ac = cost;
      cols = k2;
      cost = c2;
      cov = v2;
      R = nr;
    } else {
      allc = cols;
      ac = cost;
      mem.resize(M0);
      for (int j = 0; j < M0; j++) mem[j] = {j};
    }
  }
  int M = cols.size();
  vector<vector<int>> rc(R);
  ll inc = 0;
  for (int j = 0; j < M; j++) {
    inc += cov[j].size();
    for (int r : cov[j]) rc[r].push_back(j);
  }
  int bad = 0;
  for (auto& x : rc) bad += x.empty();
  fprintf(stderr, "rows %d cols %d inc %lld uncoverable %d\n", R, M, inc, bad);
  if (bad) return 1;
  mt19937 rng(seed);
  vector<int> w(R, 1), cn(R, 0);
  vector<ll> sc(M, 0);
  vector<char> in(M, 0), can(M, 1);
  vector<ll> ts(M, 0);
  vector<int> unc, pos(R, -1), S, sp(M, -1);
  auto au = [&](int r) {
    pos[r] = unc.size();
    unc.push_back(r);
  };
  auto ru = [&](int r) {
    int p = pos[r];
    unc[p] = unc.back();
    pos[unc[p]] = p;
    unc.pop_back();
    pos[r] = -1;
  };
  for (int r = 0; r < R; r++) au(r);
  for (int j = 0; j < M; j++) sc[j] = cov[j].size();
  ll cur = 0, best = 1e18;
  ll it = 0;
  auto add = [&](int j) {
    in[j] = 1;
    cur += cost[j];
    sp[j] = S.size();
    S.push_back(j);
    for (int r : cov[j]) {
      if (cn[r] == 0) {
        ru(r);
        for (int x : rc[r])
          if (x != j) sc[x] -= w[r], can[x] = 1;
      } else if (cn[r] == 1) {
        for (int x : rc[r])
          if (in[x] && x != j) {
            sc[x] -= w[r];
            break;
          }
      }
      cn[r]++;
    }
    sc[j] = 0;
    for (int r : cov[j])
      if (cn[r] == 1) sc[j] += w[r];
    ts[j] = it;
  };
  auto rem = [&](int j) {
    in[j] = 0;
    can[j] = 0;
    cur -= cost[j];
    int p = sp[j];
    S[p] = S.back();
    sp[S[p]] = p;
    S.pop_back();
    sp[j] = -1;
    for (int r : cov[j]) {
      cn[r]--;
      if (cn[r] == 0) {
        au(r);
        for (int x : rc[r])
          if (x != j) sc[x] += w[r], can[x] = 1;
      } else if (cn[r] == 1) {
        for (int x : rc[r])
          if (in[x]) {
            sc[x] += w[r];
            break;
          }
      }
    }
    sc[j] = 0;
    for (int r : cov[j])
      if (cn[r] == 0) sc[j] += w[r];
    ts[j] = it;
  };
  // in-set score = weight of rows covered only by j (loss)
  while (unc.size()) {
    int b = -1;
    D bs = -1;
    for (int j = 0; j < M; j++)
      if (!in[j] && sc[j] > 0) {
        D s = (D)sc[j] / cost[j] * (1 + 0.02 * (rng() % 1000) / 1000.);
        if (s > bs) bs = s, b = j;
      }
    add(b);
  }
  auto t0 = chrono::steady_clock::now();
  auto el = [&] { return chrono::duration<D>(chrono::steady_clock::now() - t0).count(); };
  vector<int> bS;
  int last = -1;
  D lt = 0;
  vector<char> lock(M, 0);
  for (int r = 0; r < R; r++)
    if (rc[r].size() == 1) lock[rc[r][0]] = 1;
  auto pick = [&](bool tabu) {
    int b = -1;
    D bs = 1e300;
    for (int j : S) {
      if (lock[j] || (tabu && j == last)) continue;
      D s = (D)sc[j] / cost[j];
      if (s < bs || (s == bs && ts[j] < ts[b])) bs = s, b = j;
    }
    return b;
  };
  while (1) {
    it++;
    if ((it & 63) == 0 && el() > secs) break;
    while (unc.empty()) {  // prune then record
      int b = pick(0);
      if (b >= 0 && sc[b] == 0) {
        rem(b);
        continue;
      }
      if (cur < best) {
        best = cur;
        bS = S;
        lt = el();
        ofstream f(out);
        map<string, int> ty;
        for (int jj : bS)
          for (int j : mem[jj]) {
            string z;
            vector<int> d;
            for (int i = 0; i < g; i++) {
              f << (allc[j][i] < ns ? sub[allc[j][i]] : 0) << " ";
              d.push_back(allc[j][i] < ns ? 1 << dim[allc[j][i]] : 0);
            }
            f << ac[j] << "\n";
            sort(d.rbegin(), d.rend());
            for (int x : d) z += to_string(x) + ",";
            ty[z]++;
          }
        fprintf(stderr, "%.1fs best %lld :", lt, best);
        for (auto& x : ty) fprintf(stderr, " %s x%d", x.first.c_str(), x.second);
        fprintf(stderr, "\n");
      }
      rem(b);
    }
    int b = pick(1);
    if (b >= 0 && S.size() > 1) {
      rem(b);
    }
    int guard = 0;
    while (unc.size() && guard++ < 50) {
      int r = unc[rng() % unc.size()];
      int bj = -1;
      D bs = -1;
      for (int j : rc[r])
        if (!in[j] && (can[j] || it - ts[j] > 30) && cur + cost[j] < best) {
          D s = (D)sc[j] / cost[j];
          if (s > bs || (s == bs && ts[j] < ts[bj])) bs = s, bj = j;
        }
      if (bj >= 0) {
        add(bj);
        last = bj;
      }
      for (int r2 : unc) {
        w[r2]++;
        for (int x : rc[r2]) sc[x]++;
      }
      if (bj < 0) break;
    }
    if (unc.size() && (rng() % 1000) == 0 && S.size() > 3) {
      int x = S[rng() % S.size()];
      if (!lock[x]) rem(x);
    }
  }
  printf("%d %d %d %d best %lld at %.1fs iters %lld\n", g * q, k, t, seed, best, lt, it);
}
