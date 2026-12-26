#!/usr/bin/env python3
"""Word list for C(3q, 3q/2, 2m-j), q = 2^m, m >= 2, -1 <= j <= m-2 (Theorem 1 of the paper).

usage: python3 family.py m j words.txt [blocks.txt]

One word per line, one entry per group: "-" group not used, "F" whole group, otherwise the nonzero
normals of a subspace, separated by commas. A normal (h, r) is written as the integer h*2^d + r.
With a fourth argument the blocks themselves are written too, on points 1..3q.
"""
import sys
from itertools import combinations, product

POLY = {2: 0b111, 3: 0b1011, 4: 0b10011, 5: 0b100101, 6: 0b1000011, 7: 0b10000011}


def words(m, j):
    d = m - j - 1
    q, Q = 1 << m, 1 << d
    out = []
    if d == 1:
        out += [((x,), (x,), (x,)) for x in range(1, q)]
    else:
        def A(x):                                  # multiplication by a root of an irreducible polynomial
            x <<= 1
            return x ^ POLY[d] if x & Q else x
        for h, r, s in product(range(1 << (j + 1)), range(Q), range(Q)):
            if (s != A(r) ^ 1) if h else (r and s and r != s):
                out.append(tuple((h << d | x,) for x in (r, s, r ^ s)))          # mixed words
        out += [((r,), (r,), (r,)) for r in range(1, Q)]                         # diagonal words
        for x, y in combinations(range(1, Q), 2):
            if y < x ^ y:
                p = (x, y, x ^ y)
                out += [((), p, p), (p, (), p), (p, p, ())]                      # full words
    a = (j + 3) // 2
    b = j + 3 - a
    for e in range(3):                                                           # half words, group e unused
        for g, f, c in ((e + 1) % 3, (e + 2) % 3, a), ((e + 2) % 3, (e + 1) % 3, b):
            for x in range(q // 2, q) if j == 0 else range(1, 1 << (m - c + 1)):
                w = [None] * 3
                w[g], w[f] = (x,), ()
                out.append(tuple(w))
    return out


def formula(m, j):
    q, Q = 1 << m, 1 << (m - j - 1)
    a = (j + 3) // 2
    T = q if j == 0 else 2 ** (m - a + 1) + 2 ** (m - (j + 3 - a) + 1) - 2
    return 8 * (Q - 1) * (q + Q - 3) + 6 * T


def cosets(m, normals):
    """All cosets of the subspace orthogonal to the given normals, as lists of labels."""
    c = {}
    for x in range(1 << m):
        c.setdefault(tuple(bin(x & n).count("1") & 1 for n in normals), []).append(x)
    return list(c.values())


def expand(m, w):
    parts = [[[]] if n is None else [[g << m | x for x in c] for c in cosets(m, n)] for g, n in enumerate(w)]
    return [sum(p, []) for p in product(*parts)]


if __name__ == "__main__":
    if len(sys.argv) not in (4, 5):
        sys.exit(__doc__)
    m, j = int(sys.argv[1]), int(sys.argv[2])
    if not (m >= 2 and -1 <= j <= m - 2):
        sys.exit(__doc__)
    W = words(m, j)
    assert len(set(W)) == len(W)
    n = 0
    for w in W:
        c = [None if x is None else {0: 1, 1: 2, 3: 4}[len(x)] for x in w]
        n += (c[0] or 1) * (c[1] or 1) * (c[2] or 1)
        assert sum((1 << m) // x for x in c if x) == 3 << (m - 1)
    assert n == formula(m, j)
    with open(sys.argv[3], "w") as f:
        for w in W:
            f.write(" ".join("-" if x is None else ",".join(map(str, x)) or "F" for x in w) + "\n")
    if len(sys.argv) == 5:
        with open(sys.argv[4], "w") as f:
            for w in W:
                for b in expand(m, w):
                    f.write(" ".join(str(p + 1) for p in sorted(b)) + "\n")
    print(f"C({3 << m},{3 << (m - 1)},{2 * m - j}) <= {n}   ({len(W)} words)")
