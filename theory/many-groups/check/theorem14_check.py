"""theorem14_check.py [k ...]: checks the computer step in the proof of Theorem 14 (g = 4, q = 16) for k = 3, 4, 5.

A = the k pairs of entries at positions j, l of the words that are full at i; S = the entries at i of the other words.
For every A it shows that no S with |S| + b(S) <= 15-k meets P for every test (P, B, C). Needs Python 3.8+ and numpy.
Every set A is reached, up to linear maps, as one set of k-1 pairs from each orbit plus one more pair; all supports S are tried.
All three cases take a few minutes on four cores."""
import os, sys, time, itertools as I
os.environ.setdefault('OPENBLAS_NUM_THREADS', '1'); os.environ.setdefault('OMP_NUM_THREADS', '1')      # one thread per process
from multiprocessing import Pool
import numpy as np
Q, N = 16, 15
FULL = (1 << 2*N) - 1
def span(gens):
    s = {0}
    for g in gens: s |= {x ^ g for x in s}
    return s
mask = lambda s: sum(1 << (x-1) for x in s if x)
spaces = sorted({mask(span(g)) for g in I.product(range(Q), repeat=4)})
dim = {s: (bin(s).count("1")+1).bit_length()-1 for s in spaces}
missed = [(P, B, C) for P in spaces for B in spaces for C in spaces if dim[P]+dim[B]+dim[C] == 8 and not P & B & C]
tests = sorted(t for t in missed if dim[t[0]] in (1, 2))              # sorted by P
PS = sorted({t[0] for t in tests}); start = [next(i for i, t in enumerate(tests) if t[0] == P) for P in PS]
rowmask = np.array([B | C << N for _, B, C in tests], dtype=np.int32)
pairs = [(a, b) for a in range(1, Q) for b in range(1, Q)]
hit = np.array([[(B >> a-1 & 1) & (C >> b-1 & 1) for _, B, C in tests] for a, b in pairs], dtype=bool)    # pair x test
GL = []
for im in I.product(range(1, Q), repeat=4):
    if len(span(im)) == Q:
        T = [0]*Q
        for x in range(Q):
            for e in range(4):
                if x >> e & 1: T[x] ^= im[e]
        GL.append(T)
ACT = np.array([[(T[a]-1)*N + T[b]-1 for a, b in pairs] for T in GL], dtype=np.int64)                     # group element x pair
def key(s):                                                          # smallest image of a set of pairs under GL(4,2)
    im = np.sort(ACT[:, list(s)], axis=1); code = im[:, 0]
    for c in range(1, len(s)): code = code*225 + im[:, c]
    return tuple(int(v) for v in im[int(code.argmin())])
def supports(size):
    S = np.array([s for s in range(1 << N) if bin(s).count("1") <= size], dtype=np.int32)
    meet = S[:, None] & np.array(PS, dtype=np.int32)[None, :]
    return S, (meet == 0), np.where((meet != 0) & (meet & (meet-1) == 0), meet, 0)
def setup(size):
    global SUP, MISS, SOLE, CNT
    SUP, m, s = supports(size); MISS = m.astype(np.float32); CNT = np.array([bin(x).count("1") for x in SUP])
    SOLE = s
def survivors(A, budget):
    """A: array of sets (rows of pair numbers); returns how many of them have a support that passes all conditions"""
    covered = hit[A].any(axis=1)                                      # set x test
    allowed = np.bitwise_and.reduceat(np.where(covered, FULL, rowmask), start, axis=1)
    active = np.logical_or.reduceat(~covered, start, axis=1)
    ia, js = np.nonzero(active.astype(np.float32) @ MISS.T < 0.5)      # support meets P for every test
    ok = np.zeros(len(A), dtype=bool); spare = budget - CNT[js]
    for x in range(N):                                                # entries for which a single word cannot do
        if not len(ia): break
        opts = np.full(len(ia), FULL, dtype=np.int32); inS = SUP[js] >> x & 1 == 1
        for p, P in enumerate(PS):
            if P >> x & 1:
                w = np.nonzero(SOLE[js, p] == 1 << x)[0]; opts[w] &= allowed[ia[w], p]
        spare = spare - (inS & (opts == 0)); keep = spare >= 0; ia, js, spare = ia[keep], js[keep], spare[keep]
    ok[ia] = True
    return int(ok.sum())
def job(r):
    A = np.array([list(r)+[p] for p in range(len(pairs)) if p not in r]); return len(A), survivors(A, SIZE)
def init(size):
    global SIZE; SIZE = size; setup(size)
def burnside(k):
    tot = 0
    for T in ACT:
        seen = [False]*225; poly = [1]+[0]*k; T = T.tolist()
        for i in range(225):
            if not seen[i]:
                n = 0
                while not seen[i]: seen[i] = True; i = T[i]; n += 1
                for d in range(k, n-1, -1): poly[d] += poly[d-n]
        tot += poly[k]
    assert tot % len(ACT) == 0; return tot // len(ACT)
if __name__ == "__main__":
    print("targets missed by the diagonal words", len(missed), "used", len(tests), "group order", len(GL), flush=True)
    assert (len(missed), len(tests), len(GL)) == (12483, 4720, 20160)
    ks = [int(a) for a in sys.argv[1:]] or [3, 4, 5]
    reps = [()]
    with Pool() as pool:
        for k in range(1, max(ks)):
            cand = [r+(p,) for r in reps for p in range(225) if p not in r]
            reps = sorted(set(pool.map(key, cand, chunksize=200))); print("orbits of %d-sets: %d" % (k, len(reps)), flush=True)
            if k+1 not in ks: continue
            t = time.time(); K = k+1
            init(16-K); z = [[(x ^ a, x ^ b) for x in range(Q) if x not in (a, b)][:K] for a, b in ((0, 1), (3, 9), (7, 12), (15, 2))]
            C = np.array([[(a-1)*N+b-1 for a, b in s] for s in z]); up = survivors(C, 16-K); init(15-K); down = survivors(C, 15-K)
            assert up == len(C) and down == 0
            with Pool(initializer=init, initargs=(15-K,)) as p2: res = p2.map(job, reps, chunksize=4)
            print("k = %d: %d sets A tested, %d survive with 15 words; control: %d of %d shift inputs survive with 16 words, %d with 15 (%.0f s)"
                  % (K, sum(a for a, _ in res), sum(b for _, b in res), up, len(C), down, time.time()-t), flush=True)
            assert sum(b for _, b in res) == 0
            print("orbits of %d-sets by Burnside's lemma: %d" % (K, burnside(K)), flush=True)
