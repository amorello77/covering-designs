#!/usr/bin/env python3
"""Delete the highest points of a design and fill the short blocks with the points you list, in that order.

usage: python3 delete_points.py design.txt v k fill out.txt

v is the number of points to keep and k the block size to fill up to. fill is a list such as 9-16 or 1,2,3. Points that are not in
the list come after it, lowest first. A covering design stays complete. For designs made of coset words, filling from one group
worked best, as long as it was not the group that lost the points. merge_search can then shrink the result.
"""
import sys


def main():
    if len(sys.argv) != 6:
        sys.exit(__doc__)
    v, k = int(sys.argv[2]), int(sys.argv[3])
    order = []
    for part in sys.argv[4].split(","):
        a, _, b = part.partition("-")
        order += range(int(a), int(b or a) + 1)
    order = [x for x in order if x <= v]
    order += [x for x in range(1, v + 1) if x not in order]
    blocks = set()
    for line in open(sys.argv[1]):
        block = {int(x) for x in line.split() if int(x) <= v}
        if not line.strip():
            continue
        for x in order:
            if len(block) >= k:
                break
            block.add(x)
        if len(block) != k:
            sys.exit(f"A block has {len(block)} points after deletion, more than k = {k}.")
        blocks.add(tuple(sorted(block)))
    with open(sys.argv[5], "w") as out:
        for block in sorted(blocks):
            out.write(" ".join(map(str, block)) + "\n")
    print(f"{v} points, blocks of {k}: {len(blocks)} blocks written to {sys.argv[5]}")


if __name__ == "__main__":
    main()
