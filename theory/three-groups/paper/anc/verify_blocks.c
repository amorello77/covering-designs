/* Direct check of a covering design: every t-subset of 1..v must lie in a block.
   gcc -O3 -march=native -fopenmp -o verify_blocks verify_blocks.c ; ./verify_blocks v k t file */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long long U;
static int v, k, t, n, L; static U *I;                       /* I[p]: set of blocks through point p */
static long long rec(int d, int from, const U *cur) {        /* number of t-sets not covered */
    long long bad = 0; U nx[L];
    for (int p = from; p <= v - (t - d); p++) {
        U any = 0; const U *q = I + (size_t)p * L;
        if (d == t - 1) { for (int i = 0; i < L; i++) any |= cur[i] & q[i]; bad += !any; continue; }
        for (int i = 0; i < L; i++) nx[i] = cur[i] & q[i];
        bad += rec(d + 1, p + 1, nx);
    }
    return bad;
}
int main(int c, char **a) {
    v = atoi(a[1]); k = atoi(a[2]); t = atoi(a[3]); int cap = 1 << 16; L = cap / 64;
    U *J = calloc((size_t)v * L, 8); FILE *f = fopen(a[4], "r"); int x;
    for (;; n++) {
        int last = 0, i;
        for (i = 0; i < k && fscanf(f, "%d", &x) == 1; i++) { if (x <= last || x > v) return puts("bad block"), 2; last = x; J[(size_t)(x - 1) * L + n / 64] |= 1ULL << (n % 64); }
        if (!i) break; if (i < k || n >= cap - 1) return puts("bad file"), 2;
    }
    int M = (n + 63) / 64; I = malloc((size_t)v * M * 8);
    for (int p = 0; p < v; p++) memcpy(I + (size_t)p * M, J + (size_t)p * L, M * 8);
    L = M; long long bad = 0;
    #pragma omp parallel for collapse(2) schedule(dynamic) reduction(+ : bad)
    for (int p = 0; p < v; p++) for (int r = 0; r < v; r++) if (r > p && t >= 3) {
        U nx[L]; for (int i = 0; i < L; i++) nx[i] = I[(size_t)p * L + i] & I[(size_t)r * L + i];
        bad += rec(2, r + 1, nx);
    }
    printf("C(%d,%d,%d) blocks=%d uncovered=%lld\n", v, k, t, n, bad); return bad != 0;
}
