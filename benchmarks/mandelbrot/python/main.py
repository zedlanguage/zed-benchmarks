"""mandelbrot - CLBG Mandelbrot set bit-packed PBM checksum benchmark (Python).
Usage: python3 main.py [N] (default N = 4000)
"""
import sys


def run(n):
    inv_n = 2.0 / n
    fnv = 14695981039346656037
    prime = 1099511628211
    mask64 = 0xFFFFFFFFFFFFFFFF
    total_bytes = 0
    inside = 0
    rem_shift = 8 - (n & 7)
    x_last = n - 1
    crs = [inv_n * x - 1.5 for x in range(n)]

    for y in range(n):
        ci = inv_n * y - 1.0
        byte_acc = 0
        bit_num = 0
        for x, cr in enumerate(crs):
            zr = zi = tr = ti = 0.0
            for _ in range(50):
                zi = 2.0 * zr * zi + ci
                zr = tr - ti + cr
                tr = zr * zr
                ti = zi * zi
                if tr + ti > 4.0:
                    break
            byte_acc <<= 1
            if tr + ti <= 4.0:
                byte_acc |= 1
                inside += 1
            bit_num += 1
            if bit_num == 8:
                fnv = ((fnv ^ byte_acc) * prime) & mask64
                total_bytes += 1
                byte_acc = 0
                bit_num = 0
            elif x == x_last:
                byte_acc <<= rem_shift
                fnv = ((fnv ^ byte_acc) * prime) & mask64
                total_bytes += 1
                byte_acc = 0
                bit_num = 0

    print(f"P4 {n} {n} bytes={total_bytes} inside={inside} fnv64={fnv:016x}")


def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 4000
    run(n)


if __name__ == "__main__":
    main()
