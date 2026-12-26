#!/usr/bin/env python3
"""Build a starting covering design C(v,k,t) from a template in templates.json.

A template splits off a small first part of p points. It lists pairs (A, d), where A is a set of points of the first part and d is a
depth, so that every set I of at most t points of the first part lies in some A with d <= |I|. For each pair, A is joined to every
block of a design C(v-p, k-|A|, t-d) on the other points. A t-set that meets the first part in I has at most t-d points left for
that design, so it is covered. A layer can also use all blocks of a small design on the first part in place of a single A.

usage: python3 build_template.py v k t out.txt [folder with designs ...]

Folders are searched like in make_start.py, and missing parts are built by the same greedy search, which gives a larger start.
"""
import json
import os
import re
import sys
from itertools import combinations

from make_start import design, index


def numbers(text):
    return tuple(int(x) for x in re.findall(r"\d+", text))


def check(p, t, layers):
    """Every set of at most t points of the first part has to lie in a layer that is not too deep for it."""
    for size in range(min(p, t) + 1):
        for subset in combinations(range(1, p + 1), size):
            for layer in layers:
                if layer["depth"] > size:
                    continue
                if "first_part" in layer:
                    if size <= numbers(layer["first_part"])[2]:
                        break
                elif set(subset) <= set(layer["fixed_points"]):
                    break
            else:
                sys.exit(f"The template misses {subset}.")


def main():
    if len(sys.argv) < 5:
        sys.exit(__doc__)
    v, k, t = map(int, sys.argv[1:4])
    templates = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "templates.json")))
    if f"{v},{k},{t}" not in templates:
        sys.exit("templates.json has: " + "  ".join(templates))
    for folder in sys.argv[5:]:
        index(folder)
    p, layers = templates[f"{v},{k},{t}"]["points_in_first_part"], templates[f"{v},{k},{t}"]["layers"]
    check(p, t, layers)
    n = v - p
    blocks = set()
    for layer in layers:
        if "first_part" in layer:
            first = design(*numbers(layer["first_part"]))
        else:
            first = [tuple(x - 1 for x in layer["fixed_points"])]
        second = design(*numbers(layer["ingredient"]))
        if first is None or second is None:
            sys.exit(f"No usable part for {layer}. Add a folder of designs.")
        for a in first:
            for b in second:
                block = set(b) | {n + x for x in a}
                extra = 0
                while len(block) < k:
                    block.add(extra)
                    extra += 1
                blocks.add(tuple(sorted(block)))
    with open(sys.argv[4], "w") as out:
        for block in sorted(blocks):
            out.write(" ".join(str(x + 1) for x in block) + "\n")
    print(f"C({v},{k},{t}) start: {len(blocks)} blocks written to {sys.argv[4]}")


if __name__ == "__main__":
    main()
