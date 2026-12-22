# Covering designs

**Adam Morello** · Computational combinatorics · December 22, 2026

This collection contains 176 covering designs from four rounds of AI-assisted search. For each parameter set, the [index](designs.csv) lists the smallest construction found in these runs, its source family, block count, file path and SHA-256 checksum.

## What a design guarantees

Suppose 65 people can attend workshops in groups of 20. Can we arrange for every possible group of six to attend at least one workshop together? The construction for **C(65,20,6)** does this in 5,785 workshops. It establishes an upper bound. A smaller construction may exist.

Each line in a design file is one block of k distinct numbers between 1 and v. Every subset of t numbers occurs in at least one block. The fourth number in the filename repeats t for compatibility with Wheeling Systems Validator.

## Selected results

| Parameters (v, k, t) | Round 3 blocks | Round 4 blocks | Removed |
|---|---:|---:|---:|
| (73, 10, 5) | 135,645 | 135,501 | 144 |
| (68, 9, 5) | 171,887 | 171,766 | 121 |
| (75, 10, 5) | 151,510 | 151,405 | 105 |
| (74, 10, 5) | 141,699 | 141,600 | 99 |

Round 4 reduced 21 of 31 targeted designs by a combined 608 blocks. The table compares successive project versions. It makes no claim of current world records, proven optimality or superiority under equal computing budgets.

## How to verify a file

Download the repository and open a terminal in its root folder. With JDK 21, run either command below. Each program accepts one file or a directory and reports the number of distinct subsets covered. For a quick test, use the 446-block example.

```sh
java Audit.java "designs/t6/25,12,06,06=446.txt"
java Direct.java "designs/t6/25,12,06,06=446.txt"
```

The expected count is 177,100. To check every file, run `java -Xmx2g Audit.java designs`. The larger cases can take several minutes. Audit groups subsets by prefix and rejects duplicate blocks. Direct marks subsets by their numerical ranks.

## Methods and credit

Adam Morello directed the experiments. Claude and ChatGPT assisted with construction, optimization, programming and verification. Starting designs were extended or trimmed, then improved by exchanging points, merging compatible blocks and redistributing subsets that would otherwise lose coverage when a block was removed.

See [sources and acknowledgments](SOURCES.md) for the underlying collections and [designs.csv](designs.csv) for individual attributions. For a reproducible citation, include the Git commit, parameter set and checksum.
