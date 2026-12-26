#!/usr/bin/env python3
"""Build a starting covering design C(v,k,t) as a product of two smaller parts.

The v points are split into a first part of V1 points and a second part with the rest. A t-set has s points in the first
part and t-s in the second, for some s from 0 to t. For each s, every block of a design C(V1,a,s) is joined to every block
of a design C(v-V1,k-a,t-s), so together the products cover every t-set. The script tries all block shapes a and keeps the
smallest product for each s.

usage: python3 make_start.py v k t V1 out.txt [folder with designs ...]

Folders are searched for files named "v,k,t,t=blocks.txt" (this repository's names) or "v_k_t.txt", one block per line.
Parts that are not in a folder are built here by a simple greedy search, which works but gives a larger start. The rounds
in this repository used parts from the La Jolla Covering Repository and JackYBT's collection (see SOURCES.md).
"""
import os
import random
import re
import sys
from functools import lru_cache
from itertools import combinations
from math import comb

FILES = {}


def index(folder):
    for root, _, names in os.walk(folder):
        for name in names:
            m = re.fullmatch(r"(\d+),(\d+),(\d+),(\d+)=\d+\.txt", name) or re.fullmatch(r"(\d+)_(\d+)_(\d+)\.txt", name)
            if not m:
                continue
            n = [int(x) for x in m.groups()]
            if len(n) == 4 and n[2] != n[3]:
                continue
            path = os.path.join(root, name)
            size = sum(1 for line in open(path) if line.strip())
            if size < FILES.get(tuple(n[:3]), (float("inf"),))[0]:
                FILES[tuple(n[:3])] = (size, path)


def greedy(v, k, t, tries=40):
    rng = random.Random(1)
    left = set(combinations(range(v), t))
    blocks = []
    while left:
        best, gain = None, -1
        pool = rng.sample(sorted(left), min(tries, len(left))) if len(left) > tries else list(left)
        for seed in pool[:tries]:
            block = set(seed)
            for extra in pool:
                if len(block | set(extra)) <= k:
                    block |= set(extra)
            while len(block) < k:
                block.add(rng.randrange(v))
            block = tuple(sorted(block))
            g = sum(c in left for c in combinations(block, t))
            if g > gain:
                best, gain = block, g
        blocks.append(best)
        left.difference_update(combinations(best, t))
    return blocks


@lru_cache(None)
def design(v, k, t):
    """Blocks of a covering design on points 0..v-1, or None if it is impossible or too big to build here."""
    if t == 0:
        return [tuple(range(min(k, v)))]
    if t > v:
        return []
    if k < t:
        return None
    if k >= v:
        return [tuple(range(v))]
    if t == 1:
        return [tuple(range(i, min(v, i + k))) for i in range(0, v, k)]
    if k == t:
        return list(combinations(range(v), t))
    if (v, k, t) in FILES:
        return [tuple(int(x) - 1 for x in line.split()) for line in open(FILES[v, k, t][1]) if line.strip()]
    if comb(v, t) > 60000:
        return None
    return greedy(v, k, t)


def main():
    if len(sys.argv) < 6:
        sys.exit(__doc__)
    v, k, t, v1 = map(int, sys.argv[1:5])
    for folder in sys.argv[6:]:
        index(folder)
    rng = random.Random(1)
    blocks = set()
    for s in range(max(0, t - (v - v1)), min(t, v1) + 1):
        best = None
        for a in range(s, min(k - (t - s), v1) + 1):
            left, right = design(v1, a, s), design(v - v1, k - a, t - s)
            if left is None or right is None:
                continue
            if best is None or len(left) * len(right) < best[0]:
                best = (len(left) * len(right), a, left, right)
        if best is None:
            sys.exit(f"No usable parts for the t-sets with {s} points in the first part. Add a folder of designs.")
        print(f"{s}+{t - s}: C({v1},{best[1]},{s}) x C({v - v1},{k - best[1]},{t - s}) = {best[0]}")
        for x in best[2]:
            for y in best[3]:
                block = set(x) | {p + v1 for p in y}
                while len(block) < k:
                    block.add(rng.randrange(v))
                blocks.add(tuple(sorted(block)))
    with open(sys.argv[5], "w") as out:
        for block in sorted(blocks):
            out.write(" ".join(str(p + 1) for p in block) + "\n")
    print(f"C({v},{k},{t}) start: {len(blocks)} blocks written to {sys.argv[5]}")


if __name__ == "__main__":
    main()
