#!/usr/bin/env python3
"""The two bounds on a+b in the proof of Theorem 14, by integer programming (needs highspy, numpy).

usage: python3 pair_lemmas.py 5    a+b-e <= 8 for t = 5, neither group whole in a word of form II
       python3 pair_lemmas.py 6    a+b-e <= 6 for t = 6, each group whole in exactly one word of form II
"""
import sys,numpy as np, highspy
from itertools import combinations as C
P=list(range(1,8)); L=sorted({tuple(sorted((a,b,a^b))) for a,b in C(P,2)})
def run(kind):
    h=highspy.Highs(); h.setOptionValue('output_flag',False); h.setOptionValue('time_limit',100.0); h.setOptionValue('threads',2)
    N={(x,y):h.addIntegral(0,30) for x in P for y in P}
    A={x:h.addBinary() for x in P};B={x:h.addBinary() for x in P}
    H=sum(N.values())
    if kind==5:   # neither group whole in form II, strength 5
        for x in P: h.addConstr(sum(N[x,y] for y in P)>=1); h.addConstr(sum(N[y,x] for y in P)>=1)
        for l in L:
            for y in P:
                h.addConstr(sum(N[x,y] for x in l)>=sum(A[x] for x in l)+B[y]-3)
                h.addConstr(sum(N[y,x] for x in l)>=sum(B[x] for x in l)+A[y]-3)
        off=7
    else:         # both groups whole in exactly one form II word, strength 6; missing line L[0] on side 2, any line on side 1 (all equivalent)
        for x in P:
            for l in L[1:]:
                h.addConstr(sum(N[x,y] for y in l)>=1); h.addConstr(sum(N[y,x] for y in l)>=1)
        for x in P:
            for y in P: h.addConstr(N[x,y]>=A[x]+B[y]-1)
        # (0,2): every line except the missing one contains a chosen half-word normal
        for l in L[1:]:
            h.addConstr(sum(A[x] for x in l)<=2); h.addConstr(sum(B[x] for x in l)<=2)
        off=21
    h.maximize(sum(A.values())+sum(B.values())-H+off)
    print("strength",kind,"max of a+b-e =",h.getObjectiveValue(),h.modelStatusToString(h.getModelStatus()),"bound",h.getInfo().mip_dual_bound,flush=True)
run(int(sys.argv[1]))
