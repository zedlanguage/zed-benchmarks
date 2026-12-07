/*
 * fannkuch_redux - CLBG permutation reversal combinatorics benchmark (C).
 * Usage: fannkuch_redux [N] (default N = 11)
 */
#include <stdio.h>
#include <stdlib.h>

static void fannkuch(int n, int *out_checksum, int *out_max_flips) {
    int perm[32];
    int perm1[32];
    int count[32];

    for (int i = 0; i < n; ++i) {
        perm1[i] = i;
    }

    int max_flips = 0;
    int checksum = 0;
    int perm_count = 0;
    int r = n;

    for (;;) {
        while (r != 1) {
            count[r - 1] = r;
            --r;
        }
        for (int i = 0; i < n; ++i) {
            perm[i] = perm1[i];
        }
        int flips = 0;
        int k;
        while ((k = perm[0]) != 0) {
            int k2 = (k + 1) >> 1;
            for (int i = 0; i < k2; ++i) {
                int tmp = perm[i];
                perm[i] = perm[k - i];
                perm[k - i] = tmp;
            }
            ++flips;
        }
        if (flips > max_flips) {
            max_flips = flips;
        }
        checksum += (perm_count & 1) == 0 ? flips : -flips;

        for (;;) {
            if (r == n) {
                *out_checksum = checksum;
                *out_max_flips = max_flips;
                return;
            }
            int perm0 = perm1[0];
            for (int i = 0; i < r; ++i) {
                perm1[i] = perm1[i + 1];
            }
            perm1[r] = perm0;
            count[r] -= 1;
            if (count[r] > 0) {
                break;
            }
            ++r;
        }
        ++perm_count;
    }
}

int main(int argc, char **argv) {
    int n = (argc > 1) ? atoi(argv[1]) : 11;
    if (n < 2 || n > 20) {
        return 1;
    }
    int checksum = 0, max_flips = 0;
    fannkuch(n, &checksum, &max_flips);
    printf("%d\nPfannkuchen(%d) = %d\n", checksum, n, max_flips);
    return 0;
}
