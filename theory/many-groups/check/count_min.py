"""count_min.py m h: all completing families of q words for g = h+1, by SAT with blocking clauses (needs python-sat).
Also counts DISTINCT shift families by building them, and tests part (a) and (b) of Lemma 6 on every family."""
import sys, itertools as I
from math import factorial
from pysat.solvers import Cadical153
from pysat.card import CardEnc, EncType
m, h = int(sys.argv[1]), int(sys.argv[2]); q = 1 << m
S = {0: {frozenset([0])}}
for d in range(1, m+1): S[d] = {frozenset(s | {x ^ y for y in s}) for s in S[d-1] for x in range(1, q) if x not in s}
cols = [tuple(xs[:i]+(0,)+xs[i:]) for i in range(h) for xs in I.product(range(1, q), repeat=h-1)]; idx = {w: k+1 for k, w in enumerate(cols)}
sol = Cadical153()
for cl in CardEnc.atmost(list(idx.values()), q, encoding=EncType.seqcounter).clauses: sol.add_clause(cl)
for r in I.product(range(m+1), repeat=h):
    if sum(r) != m: continue
    for N in I.product(*(S[m-x] for x in r)):
        if len(frozenset.intersection(*N)) == 1:
            sol.add_clause([idx[w] for w in cols if all(x in n for x, n in zip(w, N))])       # 0 (full) is in every N
shift = set()
for a in I.permutations(range(q), h):
    if a[0]: continue
    free = [z for z in range(q) if z not in a]
    for f in I.product(range(h), repeat=len(free)):
        F = dict(zip(a, range(h))) | dict(zip(free, f))
        shift.add(frozenset(tuple(0 if F[z] == j else z ^ a[j] for j in range(h)) for z in range(q)))
found = set()
while sol.solve():
    M = sol.get_model(); fam = frozenset(w for w, k in idx.items() if M[k-1] > 0)
    found.add(fam); sol.add_clause([-idx[w] for w in fam])
two = fail = 0
for fam in found:
    for i in range(h):
        A = [w for w in fam if w[i] == 0]
        if len(A) != 2: continue
        two += 1; us = {A[0][j] ^ A[1][j] for j in range(h) if j != i}; seen = sorted(w[i] for w in fam if w[i])
        fail += not (len(us) == 1 and 0 not in us and seen == [x for x in range(1, q) if x not in us])
print(f"q={q} h={h} (g={h+1}): families {len(found)}, distinct shift families {len(shift)}, equal sets: {found == shift}, sizes {set(map(len, found))}, "
      f"formula {factorial(q-1)//factorial(q-h)*h**(q-h)}; full-twice positions {two}, Lemma 6 failures {fail}", flush=True)
