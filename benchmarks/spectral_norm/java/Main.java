// spectral_norm - CLBG eigenvalue spectral-norm benchmark (Java).
// Usage: java Main [N] (default N = 2000)

import java.util.Arrays;
import java.util.Locale;

public final class Main {
    private static double evalA(int i, int j) {
        int ij = i + j;
        return 1.0 / ((ij * (ij + 1)) / 2 + i + 1);
    }

    private static void evalATimesU(double[] u, double[] au) {
        int n = u.length;
        for (int i = 0; i < n; i++) {
            double sum = 0.0;
            for (int j = 0; j < n; j++) {
                sum += evalA(i, j) * u[j];
            }
            au[i] = sum;
        }
    }

    private static void evalAtTimesU(double[] u, double[] atu) {
        int n = u.length;
        for (int i = 0; i < n; i++) {
            double sum = 0.0;
            for (int j = 0; j < n; j++) {
                sum += evalA(j, i) * u[j];
            }
            atu[i] = sum;
        }
    }

    private static void evalAtATimesU(double[] u, double[] atau, double[] tmp) {
        evalATimesU(u, tmp);
        evalAtTimesU(tmp, atau);
    }

    private static double runOnce(int n) {
        double[] u = new double[n];
        double[] v = new double[n];
        double[] tmp = new double[n];
        Arrays.fill(u, 1.0);
        for (int iter = 0; iter < 10; iter++) {
            evalAtATimesU(u, v, tmp);
            evalAtATimesU(v, u, tmp);
        }
        double vbv = 0.0, vv = 0.0;
        for (int i = 0; i < n; i++) {
            vbv += u[i] * v[i];
            vv += v[i] * v[i];
        }
        return Math.sqrt(vbv / vv);
    }

    public static void main(String[] args) {
        int n = args.length > 0 ? Integer.parseInt(args[0]) : 2000;
        String warmEnv = System.getenv("ZED_BENCH_WARM_ITERS");
        int warmIters = (warmEnv != null && !warmEnv.isEmpty()) ? Integer.parseInt(warmEnv) : 0;
        for (int w = 0; w < warmIters; w++) {
            runOnce(n);
        }
        long t0 = warmIters > 0 ? System.nanoTime() : 0L;
        double res = runOnce(n);
        if (warmIters > 0) {
            System.err.println("WARM_NS=" + (System.nanoTime() - t0));
        }
        System.out.printf(Locale.ROOT, "%.9f%n", res);
    }
}
