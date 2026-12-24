# Search programs

These are the programs behind the designs in this repository. They need Linux, or WSL on Windows, `g++` and Python 3. They use no other libraries. `-march=native` tunes the program for your own processor.

```sh
cd search
g++ -O3 -march=native -std=c++17 -w -o merge_search merge_search.cpp
g++ -O3 -march=native -std=c++17 -w -o lottery_merge_search lottery_merge_search.cpp
g++ -O3 -march=native -std=c++17 -w -o symmetric_search symmetric_search.cpp
```

- `merge_search` shrinks a covering design you already have.
- `lottery_merge_search` does the same for a lottery design.
- `symmetric_search` builds a lottery design from nothing.

## Try it in a minute

Build a rough covering design for 24 points in blocks of 10, so that every 4 points share a block, then shrink it for 20 seconds:

```sh
python3 make_start.py 24 10 4 12 start.txt ../designs
mkdir -p out
./merge_search 24 10 4 start.txt 20 1 0.1 0.1 out 0.75 6 100 0.6 200
cp out/24_10_4.txt "24,10,04,04=130.txt"
java ../Audit.java "24,10,04,04=130.txt"
```

The start has 197 blocks and the result should have about 130. The checker reads v, k, t and the block count from the file name, so use the count your run printed. The smallest known design is smaller still. This example only shows the steps.

## Improve a design from this repository

Start from any file and give the search more time. The arguments are v, k, t, the start file, seconds, a random seed and the settings we used:

```sh
./merge_search 38 10 6 "../designs/t6/38,10,06,06=28633.txt" 1800 1 0.1 0.1 out 0.75 6 100 0.6 200
```

For a lottery design, add m after t and one more number at the end, the share of time spent on waiving:

```sh
./lottery_merge_search 46 10 6 7 "../lottery/t6-m7/46,10,06,07=28785.txt" 1800 1 0.1 0.1 out 0.75 6 100 0.4 200 0.3
```

A result is written to `out` only if it is smaller than the start. The design stays complete at every step, so you can stop at any time. Different seeds give different results, and running several seeds at once is the easiest way to use more processor cores.

## Start a new size

`make_start.py` splits the points into two parts and joins smaller designs on each part. The fourth number is the size of the first part. Splits with 17 to 26 points in the first part shrank the most for us.

Good starts need good parts. Our rounds took parts from the [La Jolla Covering Repository](https://github.com/dmgordo/LJCR) and [JackYBT's collection](https://github.com/JackYBT/improved-covering-designs). Save the designs you need as text files named `v_k_t.txt`, one block per line, and add their folder at the end of the command. Parts it can't find are built by a simple greedy search, which gives a weaker start.

A covering design for t is also a valid start for a lottery design with the same v, k and t, because it covers more than is needed.

## Build a lottery design from nothing

`symmetric_search` needs no starting design. It looks for designs that stay the same when the points are rotated, so one block stands for a whole family of rotated blocks and the search has far less to keep track of. This finds a design where any 9 of 32 points share at least 8 with one of the blocks of 11:

```sh
./symmetric_search 32 11 8 9 1,1,2 25 1 out/result.txt
```

It takes about half a minute and gives roughly 37,000 blocks. The arguments are v, k, t, m, the symmetry, seconds, a random seed and the output file. The program prints the block count at the end. To check the design, name it in the same way as the files in `lottery` and run the checker:

```sh
cp out/result.txt "32,11,08,09=BLOCKS.txt"
java -Xmx2g ../Lottery.java "32,11,08,09=BLOCKS.txt"
```

Put the printed count in place of BLOCKS.

The symmetry `1,1,2` means one cycle, one fixed point, and multiplication by 2. In general it is `c,f,h`: the last f points stay fixed, the others form c cycles of equal length, and each h (optional, you can list several) is a number that shares no factor with the cycle length. More symmetry makes the search faster but less flexible. Symmetries that leave a few hundred block families worked best for us, so divide the block count you hope for by the size of the symmetry and try the ones between 100 and 1,000. Try several.

Four optional settings follow the output file: the starting temperature (0.35 to 0.8), the share of m-point groups left uncovered after the first pass (0.0003 to 0.002), how far the temperature falls (0.2 to 0.5) and the number of swaps compared at each step (8 to 16).

## Loosen the symmetry

A finished design can often shrink by another 1 to 3% if you restart from it with less symmetry. Part of that comes from the extra search time: in a controlled test on four designs, less symmetry clearly helped on two. The symmetry must be part of the old one: drop a multiplier, or add `@d` to rotate by multiples of d only. This continues the example above, with the rotation kept and the multiplication by 2 dropped:

```sh
./symmetric_search 32 11 8 9 1,1 40 2 out/looser.txt 0.25 0.00001 0.5 8 out/result.txt
```

The last argument is the design to start from. The low temperature (0.2 to 0.4) and the small uncovered share (about 0.00001) matter here, because higher values throw away the good start. You can repeat this in several steps, and end with no symmetry (`0,0`).

## How merging works

1. A t-point set is *unique* to a block if no other block contains it. Points of a block that appear in none of its unique sets are free, and can be changed without uncovering anything.
2. The search moves free points around so that weak blocks become weaker and strong blocks stronger.
3. When the points that two blocks need fit into one block, they are merged. A weak block can also be deleted by spreading its unique sets over the free points of several others.
4. For lottery designs, some t-sets can be left uncovered on purpose, as long as every m-point group still contains a covered one. This frees more points.

## What we learned

- Products with fairly even splits, t from 5 to 8 and k from 9 to 16 improve the most. Blocks of 8 points or fewer rarely improve.
- For lottery designs with t from 6 to 8, products often shrink by 10 to 18% when merged. With t = 4 the gains are tiny.
- For lottery designs with t from 6 to 8 and 36 points or more, building from nothing with symmetry often beats merging by a wide margin.
- Those wins came mostly from sizes that had barely been searched before. In a later study of 348 searches, full rotations gave about 4% fewer blocks than no symmetry on ordinary covering designs and 1.5 to 2% fewer on lottery designs, with the same program and time.
- For ordinary covering designs, building from nothing with symmetry came out at least 17% above the best known size in every case we tried.

If you find a smaller design, please publish it. A link back here is welcome.
