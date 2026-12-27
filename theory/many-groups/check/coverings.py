"""coverings.py g m shift|subspaces [blocks.txt]: builds the covering of Theorem 12, counts it and checks it. Standard library only.

A word is a tuple with one entry per group: None = missed, 0 = the whole group, x > 0 = the two halves with normal x.
The check runs over all choices of normal spaces N_i for targets that are affinely independent in each group (Section 2), and over all
t-subsets of the points when there are at most a million of them."""
import sys, itertools as I
from math import comb
def build(g, m, mode):
    q, h = 1 << m, g-1; W = [(x,)*g for x in range(1, q)]
    for e in range(1, (g+1)//2):
        for E in I.combinations(range(g), e):
            occ = [i for i in range(g) if i not in E]
            if e == 1 and mode == "shift":
                assert q >= h                                    # a_j = 0, 1, ..., h-1 and f(z) = z mod h
                for z in range(q):
                    W.append(tuple(None if i in E else 0 if occ.index(i) == z % h else z ^ occ.index(i) for i in range(g)))
            else:
                for k, F in enumerate(I.combinations(occ, e)):
                    c = (m-1+k)//h if e == 1 else max(0, -(-e*(m+e-1)//(g-e))-e)
                    W += [tuple(None if i in E else 0 if i in F else x for i in range(g)) for x in range(1, 1 << (m-c))]
    if g % 2 == 0: W += [tuple(0 if i in F else None for i in range(g)) for F in I.combinations(range(g), g//2)]
    assert len(set(W)) == len(W); return W
def blocks(W, g, q):
    half = lambda x, c: [p for p in range(q) if bin(p & x).count("1") % 2 == c]
    for w in W:
        for ch in I.product(*[[[]] if x is None else [range(q)] if x == 0 else [half(x, 0), half(x, 1)] for x in w]):
            yield tuple(i*q+p for i, s in enumerate(ch) for p in s)
def subspaces(m):
    S = {m: {frozenset(range(1 << m))}}; q = 1 << m
    low = {0: {frozenset([0])}}
    for d in range(1, m+1): low[d] = {frozenset(s | {x ^ y for y in s}) for s in low[d-1] for x in range(1, q) if x not in s}
    return {m-d: sorted(map(sorted, low[d])) for d in low}       # by codimension
def check_spaces(W, g, m):
    t = m+g-1; Sp = subspaces(m); tot = miss = 0; full = [sum(1 << n for n, w in enumerate(W) if w[i] == 0) for i in range(g)]
    by = [[sum(1 << n for n, w in enumerate(W) if w[i] == x) for x in range(1 << m)] for i in range(g)]
    M = [{c: [full[i] | sum(by[i][x] for x in s if x) for s in Sp[c]] for c in Sp} for i in range(g)]
    for o in range(1, g+1):
        for O in I.combinations(range(g), o):
            for cs in I.product(range(m+1), repeat=o):
                if sum(cs) != t-o: continue
                for front in I.product(*[M[i][c] for i, c in zip(O[:-1], cs[:-1])]):
                    a = -1
                    for x in front: a &= x
                    last = M[O[-1]][cs[-1]]; tot += len(last); miss += sum(1 for x in last if not a & x)
    return tot, miss
if __name__ == "__main__":
    g, m, mode = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]; q, t = 1 << m, m+g-1
    W = build(g, m, mode); B = list(blocks(W, g, q)); assert all(len(b) == g*q//2 for b in B) and len(set(B)) == len(B)
    if len(sys.argv) > 4: open(sys.argv[4], "w").write("\n".join(" ".join(str(p+1) for p in b) for b in B)+"\n")
    print(f"C({g*q},{g*q//2},{t}) <= {len(B)} ({mode})", flush=True)
    if comb(g*q, t) <= 10**6:
        pt = [sum(1 << n for n, b in enumerate(B) if p in b) for p in range(g*q)]
        def rec(k, start, a):
            if k == 0: return 0 if a else 1
            return sum(rec(k-1, p+1, a & pt[p]) for p in range(start, g*q-k+1))
        print(f"  all {comb(g*q, t)} t-subsets: {rec(t, 0, -1)} missed", flush=True)
    print("  choices of normal spaces: %d, missed %d" % check_spaces(W, g, m), flush=True)
