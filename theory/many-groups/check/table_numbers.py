"""table_numbers.py: Schoenheim bound, both choices in Theorem 12, and the crossover near q = 2^86. Standard library only."""
from math import comb
def sch(v, k, t):
    L = 1
    for i in range(t-1, -1, -1): L = -(-(v-i)*L//(k-i))
    return L
def layers(g, m, shift):
    q, h = 2**m, g-1; tot = 2**g*(q-1); per = []
    for e in range(1, (g+1)//2):
        c = max(0, -(-e*(m+e-1)//(g-e))-e)
        n = comb(g-e, e)*(2**(m-c)-1)
        if e == 1: n = q if shift else sum(2**(m-(m-1+i)//h)-1 for i in range(h))
        per.append(n); tot += comb(g, e)*2**(g-2*e)*n
    return tot + (comb(g, g//2) if g % 2 == 0 else 0), per
if __name__ == "__main__":
    for g in (4, 5, 6):
        for m in range(1, 15):
            q = 2**m; s = layers(g, m, True) if q >= g-1 else (None, None); a = layers(g, m, False); b = min(x[0] for x in (s, a) if x[0])
            print("g", g, "m", m, "Schoenheim", sch(g*q, g*q//2, m+g-1), "2^g q", 2**g*q, "shift", s, "subspaces", a, "best/2^g q %.3f" % (b/(2**g*q)))
    for g in range(3, 12):
        for m in range(1, 40): assert sch(g*2**m, g*2**(m-1), m+g-1) >= 2**g*2**m
    print("Schoenheim >= 2^g q for g <= 11, m < 40: ok")
    from math import log
    def ratio(m):      # g = 4: estimate for arbitrary blocks over the 16 n_1 + 6 blocks of Theorem 12 (Section 1)
        t = m+3; r = 1 << (t*t-1).bit_length()
        n1 = sum(2**(m-(m-1+i)//3)-1 for i in range(3))
        return 4*comb(3*r, t)/comb(2*r, t)*(1+log(comb(2*r, t)))/(16*n1+6) if r <= 2**m else 9
    print("arbitrary blocks first below the affine construction at m =", next(m for m in range(1, 200) if ratio(m) < 1))
