#!/usr/bin/env python3
"""Write out the blocks of a word list made by coset_words or by theory/three-groups/generate.py.

usage: python3 expand_words.py g n words.txt out.txt

g groups of 2^n points. Group i (from 0) holds the points i*2^n+1 to (i+1)*2^n, and point i*2^n+1+x has the label x. Each line of
the word list has one bitmask of labels per group, then the number of blocks. Every coset of each mask is used.
"""
import sys
from itertools import product


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    g, n = int(sys.argv[1]), int(sys.argv[2])
    q = 1 << n
    blocks = set()
    for line in open(sys.argv[3]):
        numbers = [int(x) for x in line.split()]
        if not numbers:
            continue
        choices = []
        for group, mask in enumerate(numbers[:g]):
            labels = [x for x in range(q) if mask >> x & 1]
            cosets = {tuple(sorted(x ^ shift for x in labels)) for shift in range(q)}
            choices.append([tuple(group * q + 1 + x for x in coset) for coset in cosets])
        for parts in product(*choices):
            blocks.add(tuple(sorted(sum(parts, ()))))
    sizes = {len(b) for b in blocks}
    if len(sizes) != 1:
        sys.exit(f"Blocks have different sizes: {sorted(sizes)}")
    with open(sys.argv[4], "w") as out:
        for block in sorted(blocks):
            out.write(" ".join(map(str, block)) + "\n")
    print(f"{g * q} points, blocks of {sizes.pop()}: {len(blocks)} blocks written to {sys.argv[4]}")


if __name__ == "__main__":
    main()
