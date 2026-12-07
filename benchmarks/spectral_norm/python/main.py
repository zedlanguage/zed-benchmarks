"""spectral_norm - CLBG eigenvalue spectral-norm benchmark (Python).
Usage: python3 main.py [N] (default N = 2000)
"""
import math
import sys


def eval_a_times_u(u):
    n = len(u)
    out = [0.0] * n
    for i in range(n):
        s = 0.0
        for j, uj in enumerate(u):
            ij = i + j
            s += uj / (((ij * (ij + 1)) >> 1) + i + 1)
        out[i] = s
    return out


def eval_at_times_u(u):
    n = len(u)
    out = [0.0] * n
    for i in range(n):
        s = 0.0
        for j, uj in enumerate(u):
            ij = i + j
            s += uj / (((ij * (ij + 1)) >> 1) + j + 1)
        out[i] = s
    return out


def eval_ata_times_u(u):
    return eval_at_times_u(eval_a_times_u(u))


def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 2000
    u = [1.0] * n
    v = [0.0] * n
    for _ in range(10):
        v = eval_ata_times_u(u)
        u = eval_ata_times_u(v)
    vbv = sum(ui * vi for ui, vi in zip(u, v))
    vv = sum(vi * vi for vi in v)
    print(f"{math.sqrt(vbv / vv):.9f}")


if __name__ == "__main__":
    main()
