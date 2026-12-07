/*
 * spectral_norm - CLBG eigenvalue spectral-norm benchmark (C).
 * Usage: spectral_norm [N] (default N = 2000)
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static inline double eval_a(int i, int j) {
    int ij = i + j;
    return 1.0 / (double)((ij * (ij + 1)) / 2 + i + 1);
}

static void eval_a_times_u(int n, const double *restrict u, double *restrict au) {
    for (int i = 0; i < n; ++i) {
        double sum = 0.0;
        for (int j = 0; j < n; ++j) {
            sum += eval_a(i, j) * u[j];
        }
        au[i] = sum;
    }
}

static void eval_at_times_u(int n, const double *restrict u, double *restrict atu) {
    for (int i = 0; i < n; ++i) {
        double sum = 0.0;
        for (int j = 0; j < n; ++j) {
            sum += eval_a(j, i) * u[j];
        }
        atu[i] = sum;
    }
}

static void eval_ata_times_u(int n, const double *u, double *atau, double *tmp) {
    eval_a_times_u(n, u, tmp);
    eval_at_times_u(n, tmp, atau);
}

int main(int argc, char **argv) {
    int n = (argc > 1) ? atoi(argv[1]) : 2000;
    double *u = (double *)malloc((size_t)n * sizeof(double));
    double *v = (double *)malloc((size_t)n * sizeof(double));
    double *tmp = (double *)malloc((size_t)n * sizeof(double));
    if (!u || !v || !tmp) {
        return 1;
    }
    for (int i = 0; i < n; ++i) {
        u[i] = 1.0;
        v[i] = 0.0;
    }
    for (int iter = 0; iter < 10; ++iter) {
        eval_ata_times_u(n, u, v, tmp);
        eval_ata_times_u(n, v, u, tmp);
    }
    double vbv = 0.0, vv = 0.0;
    for (int i = 0; i < n; ++i) {
        vbv += u[i] * v[i];
        vv += v[i] * v[i];
    }
    printf("%.9f\n", sqrt(vbv / vv));
    free(tmp);
    free(v);
    free(u);
    return 0;
}
