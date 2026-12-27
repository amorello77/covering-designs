"""min_words.py g m: exact minimum number of words in a completing family, by integer program (needs highspy and numpy)."""
import sys, itertools as I, numpy as np, highspy
g, m = int(sys.argv[1]), int(sys.argv[2]); q = 1 << m; h = g-1
S = {0: {frozenset([0])}}
for d in range(1, m+1): S[d] = {frozenset(s | {x ^ y for y in s}) for s in S[d-1] for x in range(1, q) if x not in s}
cols = [(i, xs) for i in range(h) for xs in I.product(range(1, q), repeat=h-1)]
rows = set()
for r in I.product(range(m+1), repeat=h):
    if sum(r) != m: continue
    for N in I.product(*(S[m-x] for x in r)):
        if len(frozenset.intersection(*N)) > 1: continue
        rows.add(frozenset(k for k, (i, xs) in enumerate(cols) if all(x in N[j] for x, j in zip(xs, [j for j in range(h) if j != i]))))
H = highspy.Highs(); H.setOptionValue("output_flag", False); H.setOptionValue("time_limit", 50.0); n = len(cols)
H.addVars(n, np.zeros(n), np.ones(n))
for k in range(n): H.changeColCost(k, 1); H.changeColIntegrality(k, highspy.HighsVarType.kInteger)
for r in rows: r = sorted(r); H.addRow(1, 1e30, len(r), np.array(r), np.ones(len(r)))
H.run(); f = H.getInfo()
print(f"g={g} q={q}: minimum {f.objective_function_value:g}, proved bound {f.mip_dual_bound:g}, {H.modelStatusToString(H.getModelStatus())}")
