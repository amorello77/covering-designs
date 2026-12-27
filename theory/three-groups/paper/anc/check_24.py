"""Independent finite checks for the 24-point coset-word bounds. Standard Python 3.10+.
Checks proof inequalities, not an enumeration of all possible designs.
"""
from itertools import combinations, combinations_with_replacement, product
from math import comb
V = range(8)
pts = frozenset(range(1,8))
planes = sorted({frozenset((x,y,x^y)) for x,y in combinations(pts,2)},key=sorted)
assert len(planes)==7
def sub(s):
    return [frozenset(x) for n in range(len(s)+1) for x in combinations(s,n)]
sets = sub(pts)
def hit(s):
    return sum(not p.isdisjoint(s) for p in planes)
assert [max(hit(s) for s in sets if len(s)==n) for n in range(4)]==[0,3,5,7]
for i,j in combinations(planes,2):
    assert len([s for s in sets if len(s)==2 and all(s & p for p in planes if p not in (i,j))])==1
for a in sets:
    p=[l for l in planes if l<=a]
    if len(a)==5: assert len(p)==2 and len(p[0]&p[1])==1
    if len(a)>=6: assert not set.intersection(*map(set,p))
# t=5, no type II. Single point vs plane constraints force at least
# one partner per nonzero normal and at least one partner on every unpaid plane.
# A partner shared by several single-degree vertices costs extra degrees.
def half5(e):
    best=14
    for a in sets:
        pl=[l for l in planes if l<=a]
        common=pts.intersection(*pl)
        for b in range(len(a)+1):
            if b>e and not common: continue
            if len(common)==1 and b-e>1+e: continue
            best=min(best,14-len(a)-b)
    return best
for e in range(5):
    assert 8*(7+e)+6*half5(e)>=92
# t=5, one type II. On the opposite pair the previous bound applies.
# Each of the two remaining pairs requires one half word by (0,3).
# With E=0 two are necessary since six unpaid points contain planes
# with empty common intersection, even after removing one of the four.
for a in sets:
    if len(a)>=6:
        pl=[l for l in planes if l<=a]
        for omit in planes:
            assert not set.intersection(*(set(l) for l in pl if l!=omit))
for e in range(3):
    assert 8*(7+e)+16+2*(half5(e)+2*(2 if e==0 else 1))>=92
assert 8*7+2*16+2*2>=92
for r in [(1,1,2),(1,1,3),(1,2,2)]:
    a,b,c=r
    assert 8*((((7-a)*(7-b)-c)+8)//9)+16*sum(r)>=92
# For (1,1,1), use the sharper bound 17 incidences, each word contributes 3.
assert 8*((17+2)//3)+48>=92
# t=6. Relax to all counts satisfying the proved local degree and half-word bounds.
def ok6(h,r):
    if min(r)<1: return False
    if any(h<7*min(len(s) for s in sets if hit(s)>=7-n) for n in r):return False
    if r[0]==r[1]==2 and h<18:return False
    return True
def half6(h,u,v):
    amax=7-min(len(s) for s in sets if hit(s)>=7-u)
    bmax=7-min(len(s) for s in sets if hit(s)>=7-v)
    return min(14-a-b for a in range(amax+1) for b in range(bmax+1) if a*b<=h and (h<21 or max(u,v)>1 or max(b*max(0,a-3),a*max(0,b-3))<=h-21))
bound=10000
for r in combinations_with_replacement(range(1,15),3):
    if sum(r)>=17: continue
    for h in range(34-2*sum(r)):
        if ok6(h,r):
            b=8*h+16*sum(r)+2*sum(half6(h,x,y) for x,y in combinations(r,2))
            bound=min(bound,b)
assert bound==264,bound
print("Lower-bound checks passed.")
# Independent verification on actual subsets, without normal-space row compression.
def flat(x):
    return sum(1<<i for i in V if (x&i).bit_count()%2==0)
def cosets(U):
    return set(sum(1<<(x^y) for x in V if U>>x&1) for y in V)
def check(t):
    blocks=set()
    def add(w):
        for a,b,c in product(*(cosets(u) for u in w)):
            block=a+(b<<8)+(c<<16)
            assert block.bit_count()==12 and block not in blocks
            blocks.add(block)
    def triple(x,y,z):add([flat(x),flat(y),flat(z)])
    if t==5:
        for x in pts: triple(x,x,x)
    else:
        # d=2, Ar is multiplication by alpha with alpha^2=alpha+1, w=1.
        for r,s in product(range(4),repeat=2):
            if s!=([0,2,3,1][r]^1): triple(4+r,4+s,4+(r^s))
            if r and s and r!=s: triple(r,s,r^s)
        for r in [1,2,3]:triple(r,r,r)
        for i in range(3):
            w=[flat(1)&flat(2)]*3
            w[i]=255
            add(w)
    for i,j in product(range(3),repeat=2):
        if i==j:continue
        for x in (range(1,4) if t==5 else range(4,8)):
            w=[255]*3
            w[i]=0
            w[j]=flat(x)
            add(w)
    assert len(blocks)=={5:92,6:264}[t]
    covered={a for b in blocks for a in combinations([i for i in range(24) if b>>i&1],t)}
    assert len(covered)==comb(24,t)
    print(t,len(blocks),len(covered),"zero misses")
check(5)
check(6)
# Independent test of every plane used in the full-support argument.
# d=1 uses the common-vector dimension inequality directly.
def span2(x,y): return (x,y,x^y)
def planecheck(m,j):
    q=1<<m
    d=m-j-1
    n=1<<d
    half=q if j==0 else (q>>((j+1)//2))+(q>>((j+2)//2))-2
    formula=8*(n-1)*(q+n-3)+6*half
    if d==1:
        assert m+j+3==2*m+1 and formula==8*(q-1)+6*half
        return 0
    def transform(x):
        return (2*x)%n ^ (3 if 2*x>=n else 0)
    assert len(set(map(transform,range(n))))==n
    assert len({x^transform(x) for x in range(n)})==n
    S=[(x,(x//n)*n+y,(x//n)*n+((x%n)^y)) for x in range(q) for y in range(n)]
    H={(x,y,z) for x,y,z in S if x*y*z and (x<n or y%n!=(transform(x%n)^1))}
    H.update((x,x,x) for x in range(1,n))
    L={frozenset(span2(a,b)) for a,b in combinations(range(1,n),2)}
    assert 8*len(H)+48*len(L)+6*half==formula
    planes_checked=0
    for i in range(1,len(S)):
        for k in range(i+1,len(S)):
            h=i^k
            if h<=k: continue
            planes_checked+=1
            if S[i] in H or S[k] in H or S[h] in H: continue
            proj=[frozenset(a)-{0} for a in zip(S[i],S[k],S[h])]
            if any(v in L and proj.count(v)>=2 for v in proj): continue
            assert any(w in H for w in product(*proj)),(m,j,i,k)
    assert planes_checked==(len(S)-1)*(len(S)-2)//6
    return planes_checked
for m in range(2,7):
    print("m =",m,"planes by j starting at -1:",[planecheck(m,j) for j in range(-1,m-1)])
