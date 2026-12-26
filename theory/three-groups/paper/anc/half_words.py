#!/usr/bin/env python3
"""Fewest half words with one given group unused, once the mixed, diagonal and full words of Theorem 1 are fixed.

usage: python3 half_words.py m j [seconds]     (needs highspy, numpy; compare with T in Theorem 1)
"""
import sys
import numpy as np, highspy
from family import words, formula

m, j = int(sys.argv[1]), int(sys.argv[2])
q = 1 << m
spaces, cur = [], {1}                                       # subspaces as bitmasks of their elements
for _ in range(m + 1):
    spaces.append(sorted(cur))
    nxt = set()
    for s in cur:
        el = [y for y in range(q) if s >> y & 1]
        for x in range(q):
            if not s >> x & 1:
                nxt.add(s | sum(1 << (x ^ y) for y in el))
    cur = nxt
pairs = {tuple(sum(1 << x for x in n) for n in w[:2]) for w in words(m, j) if None not in w}
rows = set()
for a in range(max(0, j + 2 - m), min(m, j + 2) + 1):
    for A in spaces[a]:
        need = {y for x, y in pairs if not x & ~A}          # what group 2 must contain
        for B in spaces[j + 2 - a]:
            if not any(not y & ~B for y in need):
                rows.add((A >> 1, B >> 1))
# keep only minimal conditions
rows = sorted(rows, key=lambda r: bin(r[0]).count("1") + bin(r[1]).count("1"))
h = highspy.Highs(); h.setOptionValue("output_flag", False)
h.setOptionValue("time_limit", float(sys.argv[3]) if len(sys.argv) > 3 else 50.0)
for i in range(2 * (q - 1)):
    h.addVar(0, 1); h.changeColCost(i, 1); h.changeColIntegrality(i, highspy.HighsVarType.kInteger)
for a, b in rows:
    i = np.array([x for x in range(q - 1) if a >> x & 1] + [q - 1 + x for x in range(q - 1) if b >> x & 1], dtype=np.int32)
    h.addRow(1.0, highspy.kHighsInf, len(i), i, np.ones(len(i)))
h.run(); f = h.getInfo()
Q = q >> (j + 1)
T = (formula(m, j) - 8 * (Q - 1) * (q + Q - 3)) // 6
print(f"m={m} j={j}: {len(rows)} conditions, T={T}, best {f.objective_function_value:.0f}, lower bound {f.mip_dual_bound:.2f}, {h.modelStatusToString(h.getModelStatus())}")
