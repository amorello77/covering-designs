# Programs for "A family of covering designs with half-size blocks from products of binary cosets"

MIT license. Python 3.9+, g++ and gcc with OpenMP. The two integer programs also need `pip install highspy numpy`.

    g++ -O3 -march=native -fopenmp -o check_rows check_rows.cpp
    gcc -O3 -march=native -fopenmp -o verify_blocks verify_blocks.c

    python3 family.py 4 0 words.txt blocks.txt     # Theorem 1 for m = 4, j = 0: C(48,24,8) <= 1272
    ./check_rows 4 8 words.txt                     # m, t, word list: every system of normal spaces, no blocks needed
    ./verify_blocks 48 24 8 blocks.txt             # v, k, t, blocks: every t-subset directly
    python3 model_minimum.py 3 1 shared            # fewest blocks among shared-label designs, m = 3, j = 1
    python3 model_minimum.py 2 0 all               # the same among all coset-word designs
    python3 half_words.py 4 2                      # fewest half words per unused group, other words fixed

`check_rows` takes a few minutes for m = 6. The rest take seconds, except that the integer programs stop at a time
limit (last argument, in seconds) for m >= 4 and for `model_minimum.py 3 1 all`.
