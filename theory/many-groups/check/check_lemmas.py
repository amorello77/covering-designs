"""check_lemmas.py m: checks every explicit target in the proofs of Lemmas 9 to 11 (failure positions, covering pairs, forced words)."""
import sys, itertools as I
m = int(sys.argv[1]); q = 1 << m; F = -1; u = 1
D = [[bin(a & b).count("1") & 1 for b in range(q)] for a in range(q)]
def solve(vs, cs): return next((d for d in range(1, q) if all(D[v][d] == c for v, c in zip(vs, cs))), None)
def ok(e, d): return e == F or (e and not D[e][d])
def fails(w, s, d, e): return not ok(w["jl".index(s)], (d, e)["jl".index(s)])
def allowed(x, pj, pl): return {(a, b) for a in {F, u, x^pj, x^pj^u} - {0} for b in {F, u, x^pl, x^pl^u} - {0} if not a == F == b}
def S(x, pj, pl): return {(a, b) for a in (F, x^pj) for b in (F, x^pl) if a and b and not a == F == b}
def cov(W, d, e): return {w for w in W if ok(w[0], d) and ok(w[1], e)}
n = dict(distinct=0, pair=0, T1=0, T2=0, case2=0)
def bgcheck(ws, pos, d, e): 
    for w, s in zip(ws, pos): assert fails(w, s, d, e), (w, pos, s)
for pj in range(2, q):
    p = pj; d, e = solve((u, p), (1, 0)), solve((u, p), (1, 1)); n["distinct"] += 1
    bgcheck([(p, p), (p^u, p^u), (u, u), (p, p), (p^u, p^u)], "ljjlj", d, e)
    assert not cov(allowed(p, p, p) | allowed(p^u, p, p), d, e)
    for pl in range(2, q):
        if pl == pj: continue
        W12 = [(pj, pl), (pj^u, pl^u)]
        for x in range(2, q):
            y = x ^ u; A = allowed(x, pj, pl) | allowed(y, pj, pl); base = W12 + [(u, u), (x, x), (y, y)]
            if x not in (pj, pj^u, pl, pl^u):
                rows = [(((u,x,pj),(1,1,1)), ((u,x,pl),(1,0,0)), "jljjl", S(x,pj,pl)), (((u,x,pj),(1,0,1)), ((u,x,pl),(1,1,0)), "jljlj", S(y,pj,pl))]
            elif x == pj and pl == pj ^ u:
                rows = [(((u,x),(1,0)), ((u,x),(0,1)), "ljjlj", {(F,u)}), (((u,x),(0,1)), ((u,x),(1,0)), "jjljl", {(u,F)})]
                assert S(x,pj,pl) == {(F,u)} and S(y,pj,pl) == {(u,F)}
            elif x == pj:
                rows = [(((u,x),(1,1)), ((u,x,pl),(1,0,0)), "jljjl", S(x,pj,pl)), (((u,x),(0,1)), ((u,x,pl),(1,0,1)), "jjljj", S(y,pj,pl))]
            else: continue
            for a, b, pos, C in rows:
                d, e = solve(*a), solve(*b); bgcheck(base, pos, d, e); assert cov(A, d, e) <= C; n["pair"] += 1
        # Lemma on cosets
        for x, y in I.product(range(2, q), repeat=2):
            if y in (x, x^u): continue
            z = x ^ y; base = W12 + [(x,x), (y,y), (z,z)]
            d, e = solve((x,y,u,pj), (0,1,1,1)), solve((x,y,u,pl), (1,0,1,0))
            assert (d is not None and e is not None) == (pj not in (x, y^u, z^u) and pl not in (x, y^u, z))
            if d and e:
                n["T1"] += 1; bgcheck(base, "jlljj", d, e)
                assert not cov(S(x,pj,pl) | S(y^u,pj,pl), d, e) and all(w[1] == F for w in cov(S(z,pj,pl), d, e))
            d, e = solve((x,y,u,pj), (1,0,1,0)), solve((x,y,u,pl), (0,1,1,1))
            assert (d is not None and e is not None) == (pj not in (x, y^u, z) and pl not in (x, y^u, z^u))
            if d and e:
                n["T2"] += 1; bgcheck(base, "ljjll", d, e)
                assert not cov(S(x,pj,pl) | S(y^u,pj,pl), d, e) and all(w[0] == F for w in cov(S(z,pj,pl), d, e))
        if pl == pj ^ u:
            for x in range(2, q):
                if x in (p, p^u): continue
                d, e = solve((x,p,u), (1,0,1)), solve((x,p,u), (1,1,0)); z = x ^ p; n["case2"] += 1
                bgcheck(W12 + [(x,x), (p,p), (z,z)], "ljjlj", d, e)
                assert S(p^u, pj, pl) == {(u, F)} and not ok(u, d) and not cov(S(z,pj,pl), d, e)
                assert all(w[0] == F for w in cov(S(x,pj,pl), d, e))
print("m", m, "all assertions hold; targets checked", n)
