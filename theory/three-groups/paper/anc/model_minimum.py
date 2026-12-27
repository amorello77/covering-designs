#!/usr/bin/env python3
"""Smallest coset-word design for C(3q, 3q/2, 2m-j) by integer programming (needs highspy, numpy).

usage: python3 model_minimum.py m j shared|all [seconds]
shared: words with a shared (j+1)-bit label, as in Theorem 6.   all: every coset word.
"""
import sys
from itertools import combinations, product
import numpy as np, highspy

m, j, model = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
limit = float(sys.argv[4]) if len(sys.argv) > 4 else 60.0
q, t, d = 1 << m, 2 * m - j, m - j - 1

spaces, cur = [], {frozenset([0])}
for _ in range(m + 1):
    spaces.append(sorted(cur, key=sorted))
    cur = {s | {a ^ x for a in s} for s in cur for x in range(q) if x not in s}
planes = [p - {0} for p in spaces[2] if model == "all" or max(p) < 1 << d]
P = range(1, q)
W, cost = [], []
for w in product(P, repeat=3):
    if model == "all" or len({x >> d for x in w}) == 1:
        W.append(tuple(frozenset([x]) for x in w)); cost.append(8)
for a, b in product(planes, repeat=2):
    for g in range(3):
        w = [a, b]; w.insert(g, frozenset()); W.append(tuple(w)); cost.append(16)
for e in range(3):
    for g in range(3):
        if g != e:
            for x in P:
                w = [frozenset()] * 3; w[e] = None; w[g] = frozenset([x]); W.append(tuple(w)); cost.append(2)

# words fitting a normal space in one group, as bitmasks over the word list
fit = [{N: sum(1 << i for i, w in enumerate(W) if w[g] is not None and w[g] <= N) for S in spaces for N in S} for g in range(3)]
full = (1 << len(W)) - 1
rows = set()
for s in product(range(m + 2), repeat=3):
    if sum(s) == t:
        for N in product(*[spaces[m + 1 - x] if x else [None] for x in s]):
            r = full
            for g in range(3):
                if N[g] is not None:
                    r &= fit[g][N[g]]
            rows.add(r)
h = highspy.Highs()
h.setOptionValue("output_flag", False); h.setOptionValue("time_limit", limit)
for c in cost:
    h.addVar(0, 1); i = h.getNumCol() - 1; h.changeColCost(i, c); h.changeColIntegrality(i, highspy.HighsVarType.kInteger)
for r in rows:
    i = np.array([x for x in range(len(W)) if r >> x & 1], dtype=np.int32)
    assert len(i)
    h.addRow(1.0, highspy.kHighsInf, len(i), i, np.ones(len(i)))
h.run()
f = h.getInfo()
print(f"C({3*q},{3*q//2},{t}) {model}: {len(W)} words, {len(rows)} conditions, best {f.objective_function_value:.0f}, "
      f"lower bound {f.mip_dual_bound:.2f}, {h.modelStatusToString(h.getModelStatus())}")
