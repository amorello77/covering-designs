# Covering designs on four or more groups

> **Please read this first.** Only AI systems have checked these proofs. No mathematician has reviewed them. The case of five groups of eight was done before us ([see below](#earlier-work)), and our search for earlier versions of the rest was not exhaustive. If you find a mistake or an earlier source, please open an issue.

**Preprint:** [Completing the hyperplane covering on several groups of points](https://hexagonmath.org/2612.09545v1) (Hexagon 2612.09545v1, December 27, 2026). This repository has the same paper as a [PDF](paper/covering-designs-many-groups.pdf) and as [LaTeX](paper/covering-designs-many-groups.tex).

Claude, ChatGPT and Gemini found the results and checked each other's proofs. The paper says who found what. Adam Morello directed the work.

## The results

C(v,k,t) is the smallest number of k-point blocks on v points that together contain every t-point set. Take g >= 3 groups of q = 2^m points, blocks of half the points, and t = m+g-1.

- **Size:** for fixed g, C(gq, gq/2, m+g-1) is 2^g q plus terms of smaller order. The lower bound comes from Schönheim's recursion. The main part of the covering is the standard hyperplane covering.
- **Shift rule:** a simple recipe covers all t-sets that miss exactly one group, with q words per group. For four groups it gives C(4q, 2q, m+3) <= 32q-10.
- **Minimum:** for g-1 <= q <= 3(g-1), no fewer words of this kind are enough. For g >= 4, every best solution comes from the shift rule.
- **Four groups of 16:** 16 words are still the minimum. This proof uses a computer.
- **Growth:** the paper finds how fast the extra cost grows, both for affine pieces and for arbitrary blocks.

**These designs beat no published record that we know of.** Smaller ones are known at every size we could compare.

## Files

| File | What it does |
|---|---|
| [check/theorem14_check.py](check/theorem14_check.py) | Computer step for four groups of 16 (Python and numpy, a few minutes) |
| [check/support_check.cpp](check/support_check.cpp) | The same step, Claude's program in C++ |
| [check/FaceCheck.cs](check/FaceCheck.cs) | The same step, ChatGPT's separate program in C#. Run it with `verify.ps1` (PowerShell 7). |
| [check/coverings.py](check/coverings.py) | Builds the coverings in Table 1 and checks them |
| [check/check_lemmas.py](check/check_lemmas.py) | Checks the targets in the proofs of Lemmas 9 to 11 for m = 3, 4, 5 |
| [check/min_words.py](check/min_words.py), [check/count_min.py](check/count_min.py) | Smallest number of words, and all smallest solutions, for small sizes |
| [check/table_numbers.py](check/table_numbers.py) | Bounds in Table 1 and the size 2^86 in the introduction |
| [check/check_blocks.cpp](check/check_blocks.cpp), [check/check_normals.cpp](check/check_normals.cpp) | Check a list of blocks |
| [designs](designs) | Blocks for C(64,32,7) <= 502, C(128,64,8) <= 1,014 and C(256,128,9) <= 1,990 |

Each `.log` file is the output of the program with the same name.

```sh
g++ -O3 -pthread -o support_check check/support_check.cpp
./support_check 4 15 3
./support_check 4 15 4
./support_check 4 15 5
python3 check/coverings.py 4 4 shift
```

`check_normals.cpp` reports 4 more cases than `coverings.py`, because it also tests one zero space for each single group.

## Earlier work

[Castro Puertas](https://hexagonmath.org/2612.02329v1) (December 15, 2026) already treats five groups of eight. He gives a 618-block design, proves that 8 words are needed for each omitted group, and lists all 53,760 solutions by computer. Our general proofs extend his arguments.

The hyperplane covering is Theorem 2 in Gordon, Kuperberg, Patashnik and Spencer, [Asymptotically optimal covering designs](https://arxiv.org/abs/math/9511224). The method of restricting a covering and repairing it is in Gordon, Kuperberg and Patashnik, [New constructions for covering designs](https://arxiv.org/abs/math/9502238).

Our paper on [three groups](../three-groups/README.md) covers larger t.
