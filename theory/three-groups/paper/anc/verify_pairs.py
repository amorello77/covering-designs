"""Coverings of Remark 13: C(96,48,8) <= 921 and C(192,96,8) <= 633. Python 3.10+, standard library, run without -O.
Checks the 43 base blocks of C(32,24,8), from the La Jolla Coverings Repository, on every 8-subset, and the words
of forms I and II on every system that uses all three groups. Writes both coverings to the current folder.
Optional argument: a file with 921 blocks to compare.
"""
from itertools import product,combinations
from math import comb
from pathlib import Path
import sys
if not __debug__: raise RuntimeError("Enable assertions")
BASE = """1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 31 32
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 23 24 25 26 31 32
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 27 28 29 30 31 32
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 19 20 22 23 26 28 29
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 19 21 22 23 27 28 30
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 19 21 22 24 25 26 29
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 20 24 25 26 27 28 30
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 18 19 21 24 26 27 29 30
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 18 19 23 25 26 27 28 29
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 18 20 21 22 23 25 26 30
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 18 20 21 22 24 27 28 29
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 19 20 23 24 27 28 31 32
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 19 20 25 26 29 30 31 32
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 21 22 23 24 29 30 31 32
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 21 22 25 26 27 28 31 32
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 17 18 19 20 21 23 24 26 27
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 17 18 19 20 21 25 28 29 30
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 17 18 21 22 23 24 25 27 28
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 17 18 22 23 24 26 28 29 30
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 17 19 21 23 25 27 29 31 32
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 17 19 21 24 26 28 30 31 32
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 17 20 22 23 25 28 30 31 32
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 17 20 22 24 26 27 29 31 32
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 18 19 22 23 26 27 30 31 32
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 18 19 22 24 25 28 29 31 32
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 18 20 21 23 26 28 29 31 32
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 18 20 21 24 25 27 30 31 32
1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 19 20 22 23 24 25 27 29 30
1 2 3 5 6 9 11 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32
1 2 4 5 8 10 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32
1 2 5 7 12 13 14 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32
1 3 4 7 9 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32
1 3 8 9 10 12 13 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32
1 4 6 11 12 13 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32
1 6 7 8 10 11 14 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32
2 3 4 6 7 10 12 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32
2 3 6 8 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32
2 4 9 10 11 13 14 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32
2 7 8 9 11 12 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32
3 4 5 7 8 11 13 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32
3 5 10 11 12 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32
4 5 6 8 9 12 14 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32
5 6 7 9 10 13 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32"""
def read(text):
    return [tuple(sorted(map(int,l.split()))) for l in text.splitlines() if l.strip()]
base=read(BASE)
assert len(set(base))==43 and all(len(set(b))==len(b)==24 and min(b)>=1 and max(b)<=32 for b in base)
# Intersect incidence masks for all 8-subsets by extending 7-subsets.
M=[sum(1<<i for i,b in enumerate(base) if x in b) for x in range(1,33)]
checked=0
for a in combinations(range(31),7):
    mask=(1<<43)-1
    for x in a: mask &= M[x]
    for y in range(a[-1]+1,32):
        assert mask & M[y],(a,y)
        checked+=1
assert checked==comb(32,8)
print("32-point 8-subsets checked",checked)
def subspaces(m):
    layers=[{1}]
    for d in range(m):
        nxt=set()
        for s in layers[-1]:
            mem=[i for i in range(1<<m) if s>>i&1]
            for x in range(1,1<<m):
                if not s>>x&1:
                    nxt.add(s|sum(1<<(x^y) for y in mem))
        layers.append(nxt)
    return layers
def verify(m):
    q=1<<m
    W=[]
    if m==5:
        for h in range(8):
            for r,s in product(range(4),repeat=2):
                if (h and s!=([0,2,3,1][r]^1)) or (not h and r and s and r!=s):
                    W.append(tuple((4*h+x,) for x in (r,s,r^s)))
        W.extend([((x,),)*3 for x in (1,2,3)])
        for g in range(3):
            W.append(tuple(() if i==g else (1,2) for i in range(3)))
    else:
        W=[((x,),)*3 for x in range(1,q)]
    def cosets(normals):
        out={}
        for x in range(q):
            label=tuple((x&n).bit_count()%2 for n in normals)
            out.setdefault(label,[]).append(x+1)
        return out.values()
    blocks=[]
    for w in W:
        for p in product(*(cosets(a) for a in w)):
            blocks.append(tuple(x+g*q for g,b in enumerate(p) for x in b))
    main=len(blocks)
    assert main=={5:792,6:504}[m]
    # All systems with three occupied groups and independent points.
    spaces=subspaces(m)
    hits=[[[] for d in spaces] for _ in range(3)]
    for g in range(3):
        need=[sum(1<<x for x in w[g]) for w in W]
        for d,layer in enumerate(spaces):
            for s in layer:
                hits[g][d].append(sum(1<<i for i,u in enumerate(need) if s&u==u))
    total=0
    for a,b,c in product(range(m+1),repeat=3):
        if a+b+c!=3*(m+1)-8: continue
        for x in hits[0][a]:
            for y in hits[1][b]:
                xy=x&y
                for z in hits[2][c]:
                    assert xy&z,(m,a,b,c)
                    total+=1
    print(m,"three-group systems",total,"main blocks",main)
    for a,b in combinations(range(3),2):
        copies=q//16
        for row in base:
            blocks.append(tuple((a if x<=16 else b)*q+((x-1)%16)*copies+k for x in row for k in range(1,copies+1)))
    assert len(blocks)==len(set(blocks))==main+129
    assert all(len(set(b))==len(b)==3*q//2 and min(b)>=1 and max(b)<=3*q for b in blocks)
    if m==5 and len(sys.argv)>1:
        given=read(Path(sys.argv[1]).read_text(encoding="utf-8-sig"))
        assert sorted(given)==sorted(blocks)
        print("Exact match to all 921 input blocks")
    name=f"{3*q}_{3*q//2}_8_{len(blocks)}.txt"
    Path(name).write_text("".join(" ".join(map(str,row))+"\n" for row in blocks),encoding="ascii")
    print(name)
for m in (5,6): verify(m)
