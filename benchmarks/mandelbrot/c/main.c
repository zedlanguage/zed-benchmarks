/*
 * mandelbrot - CLBG Mandelbrot set bit-packed PBM checksum benchmark (C).
 * Usage: mandelbrot [N] (default N = 4000)
 */
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    int n = (argc > 1) ? atoi(argv[1]) : 4000;
    const double inv_n = 2.0 / (double)n;
    uint64_t fnv = UINT64_C(14695981039346656037);
    const uint64_t prime = UINT64_C(1099511628211);
    uint64_t total_bytes = 0;
    uint64_t inside = 0;

    for (int y = 0; y < n; ++y) {
        double ci = inv_n * (double)y - 1.0;
        unsigned int byte_acc = 0;
        int bit_num = 0;

        for (int x = 0; x < n; ++x) {
            double cr = inv_n * (double)x - 1.5;
            double zr = 0.0, zi = 0.0, tr = 0.0, ti = 0.0;
            for (int iter = 0; iter < 50; ++iter) {
                zi = 2.0 * zr * zi + ci;
                zr = tr - ti + cr;
                tr = zr * zr;
                ti = zi * zi;
                if (tr + ti > 4.0) {
                    break;
                }
            }
            byte_acc <<= 1;
            if (tr + ti <= 4.0) {
                byte_acc |= 1u;
                ++inside;
            }
            ++bit_num;
            if (bit_num == 8) {
                fnv = (fnv ^ (uint64_t)byte_acc) * prime;
                ++total_bytes;
                byte_acc = 0;
                bit_num = 0;
            } else if (x == n - 1) {
                byte_acc <<= (8 - (n & 7));
                fnv = (fnv ^ (uint64_t)byte_acc) * prime;
                ++total_bytes;
                byte_acc = 0;
                bit_num = 0;
            }
        }
    }

    printf(
        "P4 %d %d bytes=%" PRIu64 " inside=%" PRIu64 " fnv64=%016" PRIx64 "\n",
        n, n, total_bytes, inside, fnv
    );
    return 0;
}
