// mandelbrot - CLBG Mandelbrot set bit-packed PBM checksum benchmark (Java).
// Usage: java Main [N] (default N = 4000)

import java.util.Locale;

public final class Main {
    private static final long FNV_OFFSET = 0xcbf29ce484222325L;
    private static final long FNV_PRIME = 0x100000001b3L;

    private static long[] runOnce(int n) {
        double invN = 2.0 / (double) n;
        long fnv = FNV_OFFSET;
        long totalBytes = 0L;
        long inside = 0L;

        for (int y = 0; y < n; y++) {
            double ci = invN * (double) y - 1.0;
            int byteAcc = 0;
            int bitNum = 0;

            for (int x = 0; x < n; x++) {
                double cr = invN * (double) x - 1.5;
                double zr = 0.0, zi = 0.0, tr = 0.0, ti = 0.0;
                for (int iter = 0; iter < 50; iter++) {
                    zi = 2.0 * zr * zi + ci;
                    zr = tr - ti + cr;
                    tr = zr * zr;
                    ti = zi * zi;
                    if (tr + ti > 4.0) {
                        break;
                    }
                }
                byteAcc <<= 1;
                if (tr + ti <= 4.0) {
                    byteAcc |= 1;
                    inside++;
                }
                bitNum++;
                if (bitNum == 8) {
                    fnv = (fnv ^ (byteAcc & 0xFFL)) * FNV_PRIME;
                    totalBytes++;
                    byteAcc = 0;
                    bitNum = 0;
                } else if (x == n - 1) {
                    byteAcc <<= (8 - (n & 7));
                    fnv = (fnv ^ (byteAcc & 0xFFL)) * FNV_PRIME;
                    totalBytes++;
                    byteAcc = 0;
                    bitNum = 0;
                }
            }
        }
        return new long[] { totalBytes, inside, fnv };
    }

    public static void main(String[] args) {
        int n = args.length > 0 ? Integer.parseInt(args[0]) : 4000;
        String warmEnv = System.getenv("ZED_BENCH_WARM_ITERS");
        int warmIters = (warmEnv != null && !warmEnv.isEmpty()) ? Integer.parseInt(warmEnv) : 0;
        for (int w = 0; w < warmIters; w++) {
            runOnce(n);
        }
        long t0 = warmIters > 0 ? System.nanoTime() : 0L;
        long[] res = runOnce(n);
        if (warmIters > 0) {
            System.err.println("WARM_NS=" + (System.nanoTime() - t0));
        }
        System.out.printf(
            Locale.ROOT,
            "P4 %d %d bytes=%d inside=%d fnv64=%016x%n",
            n, n, res[0], res[1], res[2]
        );
    }
}
