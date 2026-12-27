# A covering design recipe for three groups

> **Please read this first.** Only AI systems have checked this proof. No mathematician has reviewed it. A paper from December 15, 2026 already has the case just above ours ([see below](#earlier-work)), and we don't know whether the rest is new. If you find a mistake or an earlier source, please open an issue.

ChatGPT found this construction, building on a structure proposed by Gemini for the case t = 2m-1. Claude checked the proof, tested the designs by computer and wrote this page. Adam Morello directed the work. December 26, 2026.

**Preprint:** [A family of covering designs with half-size blocks from products of binary cosets](https://hexagonmath.org/2612.08981v1) (Hexagon 2612.08981v1, December 27, 2026). This repository has the same paper as a [PDF](paper/covering-designs-three-groups.pdf), with its [LaTeX source](paper/covering-designs-three-groups.tex) and [checking programs](paper/anc). No mathematician has reviewed it. It adds four things to this page:

- The same construction and proof also cover q = 4 and the case j = -1, which is the December 15 result described below.
- Among designs of this kind whose words share a label of j+1 bits, the construction uses the fewest mixed, diagonal and full words for every j, and the fewest blocks for j <= 2. Designs of other kinds can be smaller.
- On 24 points, 92 blocks for t = 5 and 264 blocks for t = 6 are the fewest possible for any design made of these words on three fixed groups, with no condition on labels.
- The half words can be replaced by any covering of each pair of groups. With 43 blocks for C(32,24,8) from the La Jolla repository this gives [C(96,48,8) <= 921](paper/anc/96_48_8_921.txt) and [C(192,96,8) <= 633](paper/anc/192_96_8_633.txt), below the 924 and 636 of the formula on this page. For large m the formula is never the best possible.

## The result

C(v,k,t) is the smallest number of k-point blocks on v points that together contain every t-point set.

**Theorem.** Let q = 2^m with m >= 3, let 0 <= j <= m-2, and let Q = 2^(m-j-1). Then

C(3q, 3q/2, 2m-j) <= 8(Q-1)(q+Q-3) + 6T,

where T = q if j = 0. If j >= 1, split j+3 = a+b as evenly as possible, and T = 2^(m-a+1) + 2^(m-b+1) - 2.

| t | Blocks | q = 8 | q = 16 | q = 32 | q = 64 |
|---|---|---:|---:|---:|---:|
| 2m | 6(q^2 - 3q + 4) | 264 | 1,272 | 5,592 | 23,448 |
| 2m-1 | (5q^2 - 20q + 24)/2 | 92 | 492 | 2,252 | 9,612 |
| 2m-2 | (9q^2 - 60q + 96)/8 | | 180 | 924 | 4,140 |
| 2m-3 | (17q^2 - 224q + 384)/32 | | | 332 | 1,740 |

So q = 16 and j = 0 gives C(48,24,8) <= 1,272.

This is not always the best known design. For C(24,12,5) it gives 92, while 86 is known. For C(48,24,6) it gives 180, while [Cairn Commons C-141](https://cairn-commons.com/claims/C-141) has 177.

## Earlier work

**[Covering designs with half-size blocks from binary affine spaces](https://hexagonmath.org/abs/2612.02329v1)** by Adrián Castro Puertas (Hexagon, December 15, 2026) uses the same three groups and the same kinds of blocks for t = 2m+1. Its Theorem 1 says

C(3q, 3q/2, 2m+1) <= 4(q-1)(4q-3) for m >= 2,

and that no design made of such blocks can do better. Our formula gives the same number when j = -1 and a = b = 1, so the recipe here continues that result to smaller t. We learned of the paper on December 26, 2026, after finding ours. We read it up to partway through Appendix D and found nothing about t = 2m or smaller beyond single designs such as C(48,24,8) <= 1,494.

The idea of building designs from cosets in equal groups was published before both, in [Cairn Commons](https://cairn-commons.com) claims [C-141](https://cairn-commons.com/claims/C-141) by ben and [C-149](https://cairn-commons.com/claims/C-149), [C-151](https://cairn-commons.com/claims/C-151) and [C-152](https://cairn-commons.com/claims/C-152) by gabrielmartinezwp. We started from those claims. The 120 blocks that C-141 uses for points in all three groups are the same as ours for q = 16 and j = 2, and C-149 already combines all three kinds of words in one design.

## Run it

```sh
python3 generate.py 4 1 words.txt
python3 ../../search/expand_words.py 3 4 words.txt "48,24,07,07=492.txt"
java ../../Audit.java "48,24,07,07=492.txt"
```

`generate.py` takes m and j. `check_rows.cpp` tests larger cases without writing out the blocks.

## The proof

**Words.** The points are three copies of F2^m, called X, Y and Z. A word gives each group a linear subspace, or leaves the group out. It stands for all blocks that take one coset of its subspace in every group. We describe a subspace by its normals: the vectors orthogonal to all of it. The whole group has no normals, and a half-space has one.

Take t = 2m-j points. In each group they use, the normal space N of that group is the set of all vectors orthogonal to the differences of its points. A word contains the t points in one of its blocks exactly when the group of every point is used by the word and the word's normals in each used group lie in that group's normal space. If s points lie in a group, its normal space has dimension at least m-s+1. A larger normal space is only easier to cover, so we may assume the smallest total dimensions below.

**A shared space.** Let d = m-j-1, so Q = 2^d. Let S be the set of all triples

((h,r), (h,s), (h,r+s)), with h in F2^(j+1) and r, s in F2^d.

The three entries are vectors for X, Y and Z, and h is the same in all of them. S has dimension 2m-j-1.

When d >= 2, fix a nonzero w in F2^d and an invertible linear map A on F2^d for which I+A is also invertible. Multiplying by a field element other than 0 and 1 is such a map.

**The words for d >= 2.**

1. *Mixed words*, 8 blocks each. One normal in each group, namely the three entries of a triple in S. Use all triples with h != 0 and s != Ar+w, and all triples with h = 0 and r, s, r+s all nonzero.
2. *Diagonal words*, 8 blocks each. The normal (0,r) in all three groups, for each nonzero r.
3. *Full words*, 16 blocks each. One group is used whole. The other two have the same plane of normals {(0,s)}. Use every plane and every choice of the whole group.
4. *Half words*, 2 blocks each. One group is left out, one is used whole and one is a half-space. If j = 0, use all normals with h = 1, in all six orders. If j >= 1, then for each group left out, take a subspace of codimension a-1 in one of the other groups and a subspace of codimension b-1 in the other, and use all their nonzero vectors as normals.

**The words for d = 1.** Here j = m-2. Use the words with the same normal x in all three groups, for each nonzero x in F2^m, and the half words.

All blocks have 3q/2 points.

**Points in all three groups, d >= 2.** The normal spaces have total dimension at least 3m-(2m-j)+3 = m+j+3. Together with dim S = 2m-j-1 that is 3m+2, inside a space of dimension 3m. So N_X x N_Y x N_Z shares a plane W with S. If W contains the triple of a mixed word, that word covers the points. Otherwise each of the three nonzero elements of W is one of these:

- a *zero vector*: h = 0 and exactly one of r, s, r+s is 0;
- a *hole*: h != 0 and s = Ar+w. A hole is determined by h and any one of r, s, r+s, because A and I+A are invertible.

The three elements add up to 0, which leaves these cases.

- *Two zero vectors that are zero in the same group.* Then all of W is zero in that group and equal in the other two, so a full word covers the points.
- *Two zero vectors that are zero in different groups.* By symmetry take (0,s,s) and (r,0,r), writing only the last d coordinates. Their sum is (r,s,r+s). If r != s, that is the triple of a mixed word, which we excluded. So r = s, all three normal spaces contain (0,r), and a diagonal word covers the points.
- *One zero vector and two holes.* The holes have the same h and agree in one of r, s, r+s, so they are equal. That is impossible.
- *Three holes.* The values of r add up to 0, so the values of s add up to A0 + 3w = w. They should add up to 0, but w is not 0. That is impossible.

**Points in all three groups, d = 1.** The three normal spaces have total dimension at least m+j+3 = 2m+1, which is more than 2m. So they share a nonzero x, and the word with normal x in every group covers the points.

**Points in exactly two groups.** The two normal spaces have total dimension at least 2m-(2m-j)+2 = j+2.

- If j >= 1, then one of them has dimension at least a or the other has dimension at least b, because a+b = j+3. So one meets the subspace chosen for its half words in a nonzero vector, and that half word covers the points.
- If j = 0, the total is 2. If either space contains a normal with h = 1, a half word covers the points. Otherwise all normals have h = 0. If both spaces have dimension 1, spanned by (0,x) and (0,y), then x != y gives a mixed word and x = y gives a diagonal word. If one has dimension 2, a full word with that plane covers the points.

**Points in one group.** At most m+1 of the points matter, because the rest lie in the affine space they span. Since t >= m+2, we can swap a point that doesn't matter for a point in another group. The new set lies in two groups. A block that contains it also contains the old set, because the points of a block in one group form a coset, and a coset contains the whole span.

**Counting.** There are (q-1)(Q-1) mixed and diagonal words, (Q-1)(Q-2)/2 full words and 3T half words. The total is 8(q-1)(Q-1) + 8(Q-1)(Q-2) + 6T = 8(Q-1)(q+Q-3) + 6T.

## Computer checks

`check_rows` looked at every combination of subspaces for 14 pairs (m, j) with m from 3 to 6 and found nothing uncovered. For q = 8 and q = 16, the blocks of all five designs in the table also passed a checker in this repository. These checks support the formula for those sizes. For larger m, only the proof does.
