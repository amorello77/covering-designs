#!/usr/bin/env python3
"""Write the word list of the three-group construction of C(3q, 3q/2, 2m-j), where q = 2^m.

usage: python3 generate.py m j words.txt      (m >= 3, 0 <= j <= m-2, m <= 6)

Each line has one bitmask of labels per group (0 = the group is not used), then the number of blocks of the word.
search/expand_words.py turns the list into blocks: python3 ../../search/expand_words.py 3 m words.txt out.txt
README.md in this folder explains the construction and proves that it works.
"""
import sys
from itertools import combinations

# Irreducible polynomials over F2, used to multiply by a field element other than 0 and 1.
POLYNOMIAL = {2: 0b111, 3: 0b1011, 4: 0b10011, 5: 0b100101}


def normals(m, j):
    """The four kinds of words. A word is given by the normals of its subspace in each group, or None for an unused group."""
    q, d = 1 << m, m - j - 1
    size = 1 << d  # Q in the text
    a, b = (j + 3) // 2, j + 3 - (j + 3) // 2
    diagonal, mixed, full = [], [], []
    if d == 1:
        diagonal = [((x,), (x,), (x,)) for x in range(1, q)]
    else:
        def times(x):
            x <<= 1
            return x ^ POLYNOMIAL[d] if x & size else x

        w = 1
        for h in range(1 << (j + 1)):
            for r in range(size):
                for s in range(size):
                    if (s != times(r) ^ w) if h else (r and s and r != s):
                        mixed.append(tuple((h << d | x,) for x in (r, s, r ^ s)))
        diagonal = [((r,), (r,), (r,)) for r in range(1, size)]
        planes = {tuple(sorted((x, y, x ^ y))) for x, y in combinations(range(1, size), 2)}
        full = [tuple(() if i == g else plane for i in range(3)) for plane in sorted(planes) for g in range(3)]
    half = []
    for empty in range(3):
        for one, other, codimension in (((empty + 1) % 3, (empty + 2) % 3, a), ((empty + 2) % 3, (empty + 1) % 3, b)):
            for x in range(q // 2, q) if j == 0 else range(1, 1 << (m - codimension + 1)):
                word = [None] * 3
                word[one], word[other] = (x,), ()
                half.append(tuple(word))
    return mixed, diagonal, full, half


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    m, j = int(sys.argv[1]), int(sys.argv[2])
    if not (3 <= m <= 6 and 0 <= j <= m - 2):
        sys.exit(__doc__)
    q, size = 1 << m, 1 << (m - j - 1)
    kinds = normals(m, j)
    total, lines = 0, set()
    for word in (word for kind in kinds for word in kind):
        masks, count = [], 1
        for group in word:
            if group is None:
                masks.append(0)
                continue
            labels = [x for x in range(q) if all(bin(x & y).count("1") % 2 == 0 for y in group)]
            masks.append(sum(1 << x for x in labels))
            count *= q // len(labels)
        assert sum(bin(x).count("1") for x in masks) == 3 * q // 2
        lines.add(" ".join(map(str, masks + [count])))
        total += count
    a, b = (j + 3) // 2, j + 3 - (j + 3) // 2
    halves = q if j == 0 else 2 ** (m - a + 1) + 2 ** (m - b + 1) - 2
    assert len(lines) == sum(map(len, kinds)) and total == 8 * (size - 1) * (q + size - 3) + 6 * halves
    with open(sys.argv[3], "w") as out:
        out.write("\n".join(sorted(lines)) + "\n")
    print(f"C({3 * q},{3 * q // 2},{2 * m - j}): {total} blocks in {len(lines)} words, written to {sys.argv[3]}")


if __name__ == "__main__":
    main()
