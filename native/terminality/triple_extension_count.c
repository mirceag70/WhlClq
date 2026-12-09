/* Reviewer request r1b. Case "new triple class R + one row x added to an old triple e0".
   By the rigidity theorem (k=1, n=51) and the imbalance lemma at equality, R must have
   exactly the (A,B) pairs of the old triple e0, so only C,D of R are free.
   Necessary pair conditions checked here:
     (1) blind(R) avoids the blind sets of all classes of Q50 except e0;
     (2) blind(Q_e0 + x) avoids blind(R), where x=(o0,b,c,d), o0 = A value omitted by e0,
         b not a B value of e0 (so that Q_e0+x is injective in A and B).
   Output: number of R passing (1), number of (R,x) passing (1)+(2), first candidates.
   Any candidate still needs the full signature verifier; zero candidates excludes the case. */
#include <stdio.h>
#include <stdlib.h>
static char U[4][6][10][12];
static int TA[3], TB[3], TC[3], TD[3];

/* z is blind for rows (ra,rb,rc,rd)[0..n-1] iff every row agrees with z in some coordinate */
static int blind_pt(int n, const int *ra, const int *rb, const int *rc, const int *rd,
                    int a, int b, int c, int d) {
    for (int r = 0; r < n; r++)
        if (ra[r] != a && rb[r] != b && rc[r] != c && rd[r] != d) return 0;
    return 1;
}

int main(int argc, char **argv) {
    if (argc != 3 && argc != 4) { fprintf(stderr, "usage: ext_triple blindU.txt triple.txt [only1]\n"); return 2; }
    const int only1 = argc == 4;
    FILE *f = fopen(argv[1], "r"); if (!f) return 2;
    static char s[2881]; if (fread(s, 1, 2880, f) != 2880) return 2; fclose(f);
    int i = 0, nu = 0;
    for (int a = 0; a < 4; a++) for (int b = 0; b < 6; b++) for (int c = 0; c < 10; c++)
        for (int d = 0; d < 12; d++) { U[a][b][c][d] = s[i++] == '1'; nu += U[a][b][c][d]; }
    f = fopen(argv[2], "r"); if (!f) return 2;
    for (int r = 0; r < 3; r++) {
        if (fscanf(f, "%d %d %d %d", &TA[r], &TB[r], &TC[r], &TD[r]) != 4) return 2;
        TA[r]--; TB[r]--; TC[r]--; TD[r]--;
    }
    fclose(f);
    int o0 = 0 + 1 + 2 + 3 - TA[0] - TA[1] - TA[2];
    printf("blindU size %d, omitted A value %d\n", nu, o0 + 1);

    long long nR = 0, nRx = 0; int control = 0;
    int RC[3], RD[3];
    for (int cc = 0; cc < 1000; cc++) {
        RC[0] = cc % 10; RC[1] = cc / 10 % 10; RC[2] = cc / 100;
        for (int dd = 0; dd < 1728; dd++) {
            RD[0] = dd % 12; RD[1] = dd / 12 % 12; RD[2] = dd / 144;
            /* (1) blind(R) must avoid U */
            int ok = 1;
            for (int a = 0; a < 4 && ok; a++) for (int b = 0; b < 6 && ok; b++)
                for (int c = 0; c < 10 && ok; c++) for (int d = 0; d < 12; d++)
                    if (U[a][b][c][d] && blind_pt(3, TA, TB, RC, RD, a, b, c, d)) { ok = 0; break; }
            if (!ok) continue;
            nR++;
            if (RC[0] == TC[0] && RC[1] == TC[1] && RC[2] == TC[2] &&
                RD[0] == TD[0] && RD[1] == TD[1] && RD[2] == TD[2]) control = 1;
            if (only1) continue;
            /* (2) for each admissible x, blind(Q_e0 + x) must avoid blind(R) */
            for (int xb = 0; xb < 6; xb++) {
                if (xb == TB[0] || xb == TB[1] || xb == TB[2]) continue;
                for (int xc = 0; xc < 10; xc++) for (int xd = 0; xd < 12; xd++) {
                    int qa[4] = {TA[0], TA[1], TA[2], o0}, qb[4] = {TB[0], TB[1], TB[2], xb};
                    int qc[4] = {TC[0], TC[1], TC[2], xc}, qd[4] = {TD[0], TD[1], TD[2], xd};
                    int good = 1;
                    for (int a = 0; a < 4 && good; a++) for (int b = 0; b < 6 && good; b++)
                        for (int c = 0; c < 10 && good; c++) for (int d = 0; d < 12; d++)
                            if (blind_pt(4, qa, qb, qc, qd, a, b, c, d) &&
                                blind_pt(3, TA, TB, RC, RD, a, b, c, d)) { good = 0; break; }
                    if (!good) continue;
                    nRx++;
                    if (nRx <= 10)
                        printf("CANDIDATE R C=%d,%d,%d D=%d,%d,%d  x=(%d,%d,%d,%d)\n",
                               RC[0]+1, RC[1]+1, RC[2]+1, RD[0]+1, RD[1]+1, RD[2]+1,
                               o0+1, xb+1, xc+1, xd+1);
                }
            }
        }
    }
    printf("positive control (original e0 rows pass condition 1): %s\n", control ? "PASS" : "FAIL");
    printf("R passing (1): %lld; (R,x) passing (1)+(2): %lld\n", nR, nRx);
    return control ? 0 : 1;
}
