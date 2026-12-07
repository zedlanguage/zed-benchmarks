// graph_dijkstra - Deterministic sparse weighted directed graph shortest paths
// using CSR adjacency lists and a primitive binary min-heap priority queue (Java).
// Usage: java Main [N] (default N = 100000)

import java.util.Arrays;
import java.util.Locale;

public final class Main {
    private static final long INF_DIST = 1_000_000_000_000_000_000L;
    private static final long MASK56 = 0x00FFFFFFFFFFFFFFL;

    private static long nextRng(long[] state) {
        state[0] = (state[0] * 1103515245L + 12345L) & 0x7FFFFFFFL;
        return state[0];
    }

    private static final class MinHeap {
        long[] dists;
        int[] nodes;
        int len;

        MinHeap(int initialCap) {
            int cap = Math.max(16, initialCap);
            this.dists = new long[cap];
            this.nodes = new int[cap];
            this.len = 0;
        }

        void push(long d, int node) {
            if (len == dists.length) {
                int nextCap = dists.length * 2;
                dists = Arrays.copyOf(dists, nextCap);
                nodes = Arrays.copyOf(nodes, nextCap);
            }
            int i = len++;
            while (i > 0) {
                int p = (i - 1) >>> 1;
                if (dists[p] <= d) {
                    break;
                }
                dists[i] = dists[p];
                nodes[i] = nodes[p];
                i = p;
            }
            dists[i] = d;
            nodes[i] = node;
        }

        long popDist;
        int popNode;

        void pop() {
            popDist = dists[0];
            popNode = nodes[0];
            int n = --len;
            if (n == 0) {
                return;
            }
            long lastD = dists[n];
            int lastN = nodes[n];
            int i = 0;
            while (true) {
                int l = (i << 1) + 1;
                if (l >= n) {
                    break;
                }
                int r = l + 1;
                int best = (r < n && dists[r] < dists[l]) ? r : l;
                if (lastD <= dists[best]) {
                    break;
                }
                dists[i] = dists[best];
                nodes[i] = nodes[best];
                i = best;
            }
            dists[i] = lastD;
            nodes[i] = lastN;
        }
    }

    private static long[] runOnce(int n) {
        int edges = n * 4;
        int[] to = new int[edges];
        int[] wt = new int[edges];
        long[] dist = new long[n];
        Arrays.fill(dist, INF_DIST);

        long[] rng = new long[] { 42L };
        for (int u = 0; u < n; u++) {
            int base = u * 4;
            to[base] = (u + 1) % n;
            wt[base] = 1 + (int) (nextRng(rng) % 1000L);
            for (int e = 1; e < 4; e++) {
                int v = (int) (nextRng(rng) % n);
                if (v == u) {
                    v = (u + 2) % n;
                }
                to[base + e] = v;
                wt[base + e] = 1 + (int) (nextRng(rng) % 1000L);
            }
        }

        MinHeap heap = new MinHeap(n);
        dist[0] = 0L;
        heap.push(0L, 0);

        while (heap.len > 0) {
            heap.pop();
            long d = heap.popDist;
            int u = heap.popNode;
            if (d > dist[u]) {
                continue;
            }
            int base = u * 4;
            for (int e = 0; e < 4; e++) {
                int v = to[base + e];
                long nd = d + wt[base + e];
                if (nd < dist[v]) {
                    dist[v] = nd;
                    heap.push(nd, v);
                }
            }
        }

        long reachable = 0L;
        long maxDist = 0L;
        long sumDist = 0L;
        long chk = 0L;
        for (long dv : dist) {
            if (dv < INF_DIST) {
                reachable++;
                if (dv > maxDist) {
                    maxDist = dv;
                }
                sumDist += dv;
            }
            chk = (chk * 31L + dv) & MASK56;
        }
        return new long[] { edges, reachable, maxDist, sumDist, chk };
    }

    public static void main(String[] args) {
        int n = args.length > 0 ? Integer.parseInt(args[0]) : 100000;
        if (n < 3) {
            System.exit(1);
        }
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
            "vertices=%d edges=%d reachable=%d max_dist=%d sum_dist=%d chk=%014x%n",
            n, res[0], res[1], res[2], res[3], res[4]
        );
    }
}
