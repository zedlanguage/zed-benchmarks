// json_escape_scan - Deterministic JSON record scan, byte-class switch/LUT dispatch,
// escape length estimation, and signed integer field aggregation (Java).
// Usage: java Main [N] (default N = 1000000)

import java.nio.charset.StandardCharsets;
import java.util.Locale;

public final class Main {
    private static final int POOL_SIZE = 2048;
    private static final long MASK56 = 0x00FFFFFFFFFFFFFFL;
    private static final byte[] ESC_CHARS = { '"', '\\', 'n', 't', 'r', 'b', 'f', '/' };
    private static final byte[] PUNCT_CHARS = { '{', '}', '[', ']', ':', ',', ' ', '-' };

    private static long nextRng(long[] state) {
        state[0] = (state[0] * 1103515245L + 12345L) & 0x7FFFFFFFL;
        return state[0];
    }

    private static int classifyByte(int b) {
        switch (b) {
            case '"':
                return 1;
            case '\\':
                return 2;
            case 0x08:
            case 0x09:
            case 0x0A:
            case 0x0C:
            case 0x0D:
                return 3;
            case '{':
            case '}':
            case '[':
            case ']':
            case ':':
            case ',':
                return 5;
            case ' ':
                return 6;
            case '-':
                return 8;
            case '_':
                return 9;
            default:
                if (b < 0x20) return 4;
                if (b >= '0' && b <= '9') return 7;
                if ((b >= 'A' && b <= 'Z') || (b >= 'a' && b <= 'z')) return 9;
                if (b >= 0x80) return 10;
                return 11;
        }
    }

    private static byte[][] buildPool() {
        byte[][] pool = new byte[POOL_SIZE][];
        long[] rng = new long[] { 987654321L };
        byte[] tmp = new byte[128];

        for (int r = 0; r < POOL_SIZE; r++) {
            long idVal = nextRng(rng) % 100000L;
            long scoreVal = (nextRng(rng) % 2001L) - 1000L;
            int msgLen = 8 + (int) (nextRng(rng) % 24L);
            byte[] head = ("{\"id\":" + idVal + ",\"v\":" + scoreVal + ",\"m\":\"")
                .getBytes(StandardCharsets.US_ASCII);
            int p = head.length;
            System.arraycopy(head, 0, tmp, 0, p);

            for (int j = 0; j < msgLen; j++) {
                long t = nextRng(rng) % 100L;
                if (t < 6L) {
                    tmp[p++] = '\\';
                    tmp[p++] = ESC_CHARS[(int) (nextRng(rng) & 7L)];
                } else if (t < 11L) {
                    tmp[p++] = (byte) (nextRng(rng) & 0x1FL);
                } else if (t < 16L) {
                    tmp[p++] = (byte) 0xC3;
                    tmp[p++] = (byte) (0x80 + (nextRng(rng) & 0x3FL));
                } else if (t < 24L) {
                    tmp[p++] = PUNCT_CHARS[(int) (nextRng(rng) & 7L)];
                } else if (t < 42L) {
                    tmp[p++] = (byte) ('0' + (nextRng(rng) % 10L));
                } else {
                    long c = nextRng(rng) % 52L;
                    tmp[p++] = (byte) (c < 26L ? ('a' + c) : ('A' + (c - 26L)));
                }
            }
            tmp[p++] = '"';
            tmp[p++] = '}';
            byte[] rec = new byte[p];
            System.arraycopy(tmp, 0, rec, 0, p);
            pool[r] = rec;
        }
        return pool;
    }

    private static long[] runOnce(long n, byte[][] pool) {
        long escNeeded = 0L;
        long escSeqs = 0L;
        long tokens = 0L;
        long outBytes = 0L;
        long valSum = 0L;
        long chk = 0L;

        for (long i = 0L; i < n; i++) {
            byte[] rec = pool[(int) (((i * 131L) + (i >> 4)) & 2047L)];
            boolean inStr = false;
            boolean escaped = false;
            boolean inNum = false;
            boolean numNeg = false;
            long numAcc = 0L;
            long rchk = 0L;

            for (byte raw : rec) {
                int b = raw & 0xFF;
                int cls = classifyByte(b);
                rchk = (rchk * 31L + cls) & MASK56;

                if (inStr) {
                    if (escaped) {
                        escaped = false;
                        outBytes++;
                    } else if (cls == 1) {
                        inStr = false;
                    } else if (cls == 2) {
                        escaped = true;
                        escSeqs++;
                        escNeeded++;
                        outBytes += 2;
                    } else if (cls == 3) {
                        escNeeded++;
                        outBytes += 2;
                    } else if (cls == 4) {
                        escNeeded++;
                        outBytes += 6;
                    } else {
                        outBytes++;
                    }
                } else if (cls == 7) {
                    if (!inNum) {
                        inNum = true;
                        numNeg = false;
                        numAcc = b - '0';
                    } else {
                        numAcc = numAcc * 10L + (b - '0');
                    }
                } else if (cls == 8 && !inNum) {
                    inNum = true;
                    numNeg = true;
                    numAcc = 0L;
                } else {
                    if (inNum) {
                        valSum += numNeg ? -numAcc : numAcc;
                        inNum = false;
                    }
                    if (cls == 1) {
                        inStr = true;
                    } else if (cls == 5) {
                        tokens++;
                    }
                }
            }
            if (inNum) {
                valSum += numNeg ? -numAcc : numAcc;
            }
            chk = (chk * 131L + rchk + (i & 255L)) & MASK56;
        }
        return new long[] { escNeeded, escSeqs, tokens, outBytes, valSum, chk };
    }

    public static void main(String[] args) {
        long n = args.length > 0 ? Long.parseLong(args[0]) : 1000000L;
        byte[][] pool = buildPool();
        String warmEnv = System.getenv("ZED_BENCH_WARM_ITERS");
        int warmIters = (warmEnv != null && !warmEnv.isEmpty()) ? Integer.parseInt(warmEnv) : 0;
        for (int w = 0; w < warmIters; w++) {
            runOnce(n, pool);
        }
        long t0 = warmIters > 0 ? System.nanoTime() : 0L;
        long[] res = runOnce(n, pool);
        if (warmIters > 0) {
            System.err.println("WARM_NS=" + (System.nanoTime() - t0));
        }
        System.out.printf(
            Locale.ROOT,
            "records=%d esc_needed=%d esc_seqs=%d tokens=%d out_bytes=%d val_sum=%d chk=%014x%n",
            n, res[0], res[1], res[2], res[3], res[4], res[5]
        );
    }
}
