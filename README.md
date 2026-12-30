# Covering designs

**Adam Morello** · Computational combinatorics · December 30, 2026

This collection contains 369 covering designs and 916 lottery designs from several rounds of AI-assisted search. For each parameter set, the [covering index](designs.csv) and the [lottery index](lottery.csv) list the smallest construction found in these runs, its source family, block count, file path and SHA-256 checksum.

## What a design guarantees

Suppose 65 people can attend workshops in groups of 20. Can we arrange for every possible group of six to attend at least one workshop together? The construction for **C(65,20,6)** does this in 5,785 workshops. It establishes an upper bound. A smaller construction may exist.

Each line in a design file is one block of k distinct numbers between 1 and v. Every subset of t numbers occurs in at least one block. The fourth number in the filename repeats t for compatibility with Wheeling Systems Validator.

## Lottery designs

A lottery design **C(v,k,t,m)** asks for less. Every group of m points must share at least t points with some block, where m is larger than t. In **C(46,10,6,7)**, any seven of the 46 points have at least six in common with one of the 28,785 blocks. These files are in [lottery](lottery), and the fourth number in the filename is m.

## Selected results

| Parameters | Covering Repository | Round 5 blocks | Removed |
|---|---:|---:|---:|
| (46, 10, 6, 7) | 34,329 | 28,785 | 5,544 |
| (78, 23, 6) | 10,210 | 9,227 | 983 |
| (49, 13, 7) | 169,222 | 160,737 | 8,485 |

The middle column is the size listed on the Covering Repository at 1:22 PM Eastern on December 22, 2026, before these designs were submitted. Round 5 added 99 covering sizes and all 195 lottery sizes, and reduced 22 earlier designs. This collection makes no claim of current world records, proven optimality or superiority under equal computing budgets.

Later rounds built many lottery designs from nothing. The middle column is again the size listed on the Covering Repository on December 22, 2026, before they were submitted:

| Parameters | Covering Repository | Round 7 blocks | Removed |
|---|---:|---:|---:|
| (38, 11, 8, 9) | 275,163 | 173,964 | 101,199 |
| (31, 9, 8, 10) | 136,882 | 91,357 | 45,525 |
| (43, 12, 7, 8) | 46,420 | 35,088 | 11,332 |

Many other round 7 designs are for sizes that had no design listed at all. Gains this large say more about how little those sizes had been searched than about the method, as [what we learned](search/README.md#what-we-learned) explains.

Rounds 10 to 19 went back to covering designs. This table also shows the smallest design we knew of outside the Covering Repository:

| Parameters | Covering Repository | Published elsewhere | Blocks here | Round |
|---|---:|---:|---:|---:|
| (48, 24, 8) | 2,808 | 1,494 | 1,272 | 11 |
| (40, 20, 8) | 3,132 | 2,290 | 1,832 | 11 |
| (31, 16, 8) | 2,628 | 2,015 | 1,981 | 13 |
| (24, 12, 8) | 3,542 | | 2,970 | 15 |
| (32, 14, 8) | 12,535 | | 10,550 | 18 |
| (47, 23, 7) | 975 | | 636 | 18 |

The Covering Repository sizes are from December 24 (rounds 11 and 13) and December 26 (rounds 15 and 18), before we submitted our first design for each size. The designs published elsewhere are on [Cairn Commons](https://cairn-commons.com), and the idea behind ours started there. See [sources](SOURCES.md).

Round 25 used the same idea for lottery designs with blocks of about half the points. The middle column is the size listed on the Covering Repository on December 29, 2026, before these were submitted:

| Parameters | Covering Repository | Round 25 blocks | Removed |
|---|---:|---:|---:|
| (24, 12, 9, 11) | 750 | 476 | 274 |
| (27, 15, 9, 10) | 780 | 549 | 231 |
| (28, 14, 10, 12) | 2,081 | 1,480 | 601 |

## A recipe for half-size blocks

The C(48,24,8) design has a pattern that continues to larger sizes. [A recipe for three groups](theory/three-groups/README.md) gives the formula, a proof and a program, and there is a [preprint on Hexagon](https://hexagonmath.org/2612.08981v1) ([PDF here](theory/three-groups/paper/covering-designs-three-groups.pdf)). It continues [a result by Adrián Castro Puertas](https://hexagonmath.org/abs/2612.02329v1) from December 15, 2026 to smaller t. Only AI systems have checked our proof, and we don't know whether the rest is new.

For four or more groups there is a second paper, [Completing the hyperplane covering on several groups of points](theory/many-groups/README.md) ([Hexagon 2612.09545v1](https://hexagonmath.org/2612.09545v1)). It beats no published record that we know of. Only AI systems have checked its proofs, and it extends the case of five groups of eight by Castro Puertas.

## How to verify a file

Download the repository and open a terminal in its root folder. With JDK 21, run either command below. Each program accepts one file or a directory and reports the number of distinct subsets covered. For a quick test, use the 446-block example.

```sh
java Audit.java "designs/t6/25,12,06,06=446.txt"
java Direct.java "designs/t6/25,12,06,06=446.txt"
```

The expected count is 177,100. To check every covering design, run `java -Xmx2g Audit.java designs`. The larger cases can take several minutes. Audit groups subsets by prefix and rejects duplicate blocks. Direct marks subsets by their numerical ranks.

Lottery designs have their own checker, which marks every m-point group that shares at least t points with a block and rejects duplicate blocks:

```sh
java -Xmx2g Lottery.java "lottery/t5-m6/61,15,05,06=2595.txt"
java -Xmx2g Lottery.java lottery
```

The first command should report 55,525,372 groups. The second checks every lottery file and can take several hours. The recorded results are in [coverage.csv](coverage.csv) and [lottery_coverage.csv](lottery_coverage.csv).

## Methods and credit

Adam Morello directed the experiments. Claude and ChatGPT assisted with construction, optimization, programming and verification. Starting designs were extended or trimmed, then improved by exchanging points, merging compatible blocks and redistributing subsets that would otherwise lose coverage when a block was removed. Many round 5 searches started from a product of two smaller designs. The lottery search also let some t-subsets go uncovered, as long as every m-point group kept at least one covered t-subset.

Rounds 6 and 7 built lottery designs from nothing. ChatGPT proposed searching for designs that stay the same when the points are rotated, and Claude wrote a faster program for it. Round 9 deleted blocks from round 7 designs that turned out not to be needed.

Claude and ChatGPT worked on rounds 10 to 16 together. Round 10 joined smaller designs in a new pattern, called a template. Round 11 split the points into equal groups and searched for blocks built from regular pieces of each group, called coset words. Rounds 12 and 13 extended and trimmed the round 11 designs. Rounds 14 to 16 allowed more kinds of pieces.

Claude worked on rounds 22 to 26, which are all lottery designs. Rounds 22 to 24 used the symmetry search of round 7, almost always for sizes that had no design listed. Rounds 25 and 26 used the pieces of rounds 14 to 16, called translate words, for lottery designs. Many of these designs come in pairs, because swapping every block for the points outside it turns one lottery design into another.

The search programs and steps to run them are in [search](search).

See [sources and acknowledgments](SOURCES.md) for the underlying collections. The two indexes give individual attributions. For a reproducible citation, include the Git commit, parameter set and checksum.

## License

You are welcome to use all of this and build on it. The code is under the [MIT license](LICENSE), and the designs and data are under [CC BY 4.0](LICENSE-DESIGNS.md).
