// word_freq_hash - Deterministic synthetic corpus hashing, lowercasing, and top-K sort (Java).
// Usage: java Main [N] (default N = 500000)

import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

public final class Main {
    private static final byte[] DELIMS = { ',', '.', ';', ':', '!', '?', '\n', ' ' };

    private static long nextRng(long[] state) {
        state[0] = (state[0] * 1103515245L + 12345L) & 0x7FFFFFFFL;
        return state[0];
    }

    private static byte[] generateCorpus(int nWords) {
        byte[] buf = new byte[nWords * 12 + 64];
        int len = 0;
        long[] rng = new long[] { 123456789L };

        for (int i = 0; i < nWords; i++) {
            long r1 = nextRng(rng) % 100L;
            long w;
            if (r1 < 50L) {
                w = nextRng(rng) % 32L;
            } else if (r1 < 85L) {
                w = 32L + (nextRng(rng) % 256L);
            } else {
                w = 288L + (nextRng(rng) % 3808L);
            }
            int wlen = 4 + (int) (w % 6L);
            long c1 = nextRng(rng);
            long c2 = nextRng(rng);
            long d = nextRng(rng);
            boolean capFirst = (c1 & 3L) == 0L;
            boolean capAll = (c2 & 7L) == 0L;

            long[] wh = new long[] { w + 1L };
            for (int k = 0; k < wlen; k++) {
                long v = nextRng(wh);
                byte ch = (byte) ('a' + ((v >> 16) % 26L));
                if (capAll || (capFirst && k == 0)) {
                    ch = (byte) (ch - 32);
                }
                buf[len++] = ch;
            }
            byte sep = DELIMS[(int) (d & 7L)];
            buf[len++] = sep;
            if (sep != ' ' && sep != '\n') {
                buf[len++] = (byte) ' ';
            }
        }
        byte[] trimmed = new byte[len];
        System.arraycopy(buf, 0, trimmed, 0, len);
        return trimmed;
    }

    private static String runOnce(int nWords) {
        byte[] buf = generateCorpus(nWords);
        HashMap<String, int[]> counts = new HashMap<>(8192);
        long totalWords = 0L;
        byte[] word = new byte[16];
        int wlen = 0;

        for (byte raw : buf) {
            int b = raw & 0xFF;
            if ((b >= 'a' && b <= 'z') || (b >= 'A' && b <= 'Z')) {
                if (b >= 'A' && b <= 'Z') {
                    b += 32;
                }
                word[wlen++] = (byte) b;
            } else if (wlen > 0) {
                String key = new String(word, 0, wlen, StandardCharsets.US_ASCII);
                int[] box = counts.get(key);
                if (box == null) {
                    counts.put(key, new int[] { 1 });
                } else {
                    box[0]++;
                }
                totalWords++;
                wlen = 0;
            }
        }
        if (wlen > 0) {
            String key = new String(word, 0, wlen, StandardCharsets.US_ASCII);
            int[] box = counts.get(key);
            if (box == null) {
                counts.put(key, new int[] { 1 });
            } else {
                box[0]++;
            }
            totalWords++;
        }

        List<Map.Entry<String, int[]>> items = new ArrayList<>(counts.entrySet());
        items.sort((a, b) -> {
            int cmp = Integer.compare(b.getValue()[0], a.getValue()[0]);
            return cmp != 0 ? cmp : a.getKey().compareTo(b.getKey());
        });

        StringBuilder sb = new StringBuilder();
        sb.append("words=").append(totalWords).append(" unique=").append(items.size()).append('\n');
        int top = Math.min(10, items.size());
        for (int i = 0; i < top; i++) {
            Map.Entry<String, int[]> e = items.get(i);
            sb.append(i + 1).append(':').append(e.getKey())
                .append('=').append(e.getValue()[0]).append('\n');
        }
        return sb.toString();
    }

    public static void main(String[] args) {
        int n = args.length > 0 ? Integer.parseInt(args[0]) : 500000;
        String warmEnv = System.getenv("ZED_BENCH_WARM_ITERS");
        int warmIters = (warmEnv != null && !warmEnv.isEmpty()) ? Integer.parseInt(warmEnv) : 0;
        for (int w = 0; w < warmIters; w++) {
            runOnce(n);
        }
        long t0 = warmIters > 0 ? System.nanoTime() : 0L;
        String out = runOnce(n);
        if (warmIters > 0) {
            System.err.println("WARM_NS=" + (System.nanoTime() - t0));
        }
        System.out.print(out);
    }
}
