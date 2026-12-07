// fannkuch_redux - CLBG permutation reversal combinatorics benchmark (Java).
// Usage: java Main [N] (default N = 11)

public final class Main {
    private static int[] fannkuch(int n) {
        int[] perm = new int[n];
        int[] perm1 = new int[n];
        int[] count = new int[n];
        for (int i = 0; i < n; i++) {
            perm1[i] = i;
        }

        int maxFlips = 0;
        int checksum = 0;
        int permCount = 0;
        int r = n;

        while (true) {
            while (r != 1) {
                count[r - 1] = r;
                r--;
            }
            System.arraycopy(perm1, 0, perm, 0, n);
            int flips = 0;
            int k;
            while ((k = perm[0]) != 0) {
                int k2 = (k + 1) >> 1;
                for (int i = 0; i < k2; i++) {
                    int tmp = perm[i];
                    perm[i] = perm[k - i];
                    perm[k - i] = tmp;
                }
                flips++;
            }
            if (flips > maxFlips) {
                maxFlips = flips;
            }
            checksum += (permCount & 1) == 0 ? flips : -flips;

            while (true) {
                if (r == n) {
                    return new int[] { checksum, maxFlips };
                }
                int perm0 = perm1[0];
                for (int i = 0; i < r; i++) {
                    perm1[i] = perm1[i + 1];
                }
                perm1[r] = perm0;
                count[r] -= 1;
                if (count[r] > 0) {
                    break;
                }
                r++;
            }
            permCount++;
        }
    }

    public static void main(String[] args) {
        int n = args.length > 0 ? Integer.parseInt(args[0]) : 11;
        String warmEnv = System.getenv("ZED_BENCH_WARM_ITERS");
        int warmIters = (warmEnv != null && !warmEnv.isEmpty()) ? Integer.parseInt(warmEnv) : 0;
        for (int w = 0; w < warmIters; w++) {
            fannkuch(n);
        }
        long t0 = warmIters > 0 ? System.nanoTime() : 0L;
        int[] res = fannkuch(n);
        if (warmIters > 0) {
            System.err.println("WARM_NS=" + (System.nanoTime() - t0));
        }
        System.out.printf("%d%nPfannkuchen(%d) = %d%n", res[0], n, res[1]);
    }
}
