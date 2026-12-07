/*
 * json_escape_scan - Deterministic JSON record scan, byte-class switch/LUT dispatch,
 * escape length estimation, and signed integer field aggregation (C).
 * Usage: json_escape_scan [N] (default N = 1000000)
 */
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define POOL_SIZE 2048

static int64_t next_rng(int64_t *state) {
    *state = (*state * INT64_C(1103515245) + INT64_C(12345)) & INT64_C(0x7FFFFFFF);
    return *state;
}

static inline int classify_byte(uint8_t b) {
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
            if (b < 0x20) {
                return 4;
            }
            if (b >= '0' && b <= '9') {
                return 7;
            }
            if ((b >= 'A' && b <= 'Z') || (b >= 'a' && b <= 'z')) {
                return 9;
            }
            if (b >= 0x80) {
                return 10;
            }
            return 11;
    }
}

typedef struct {
    uint8_t data[128];
    int len;
} Record;

static int append_int(uint8_t *dst, int pos, int64_t val) {
    char tmp[32];
    int n = snprintf(tmp, sizeof(tmp), "%" PRId64, val);
    for (int i = 0; i < n; ++i) {
        dst[pos++] = (uint8_t)tmp[i];
    }
    return pos;
}

static void build_pool(Record pool[POOL_SIZE]) {
    static const uint8_t esc_chars[8] = {'"', '\\', 'n', 't', 'r', 'b', 'f', '/'};
    static const uint8_t punct_chars[8] = {'{', '}', '[', ']', ':', ',', ' ', '-'};
    int64_t rng = 987654321;

    for (int r = 0; r < POOL_SIZE; ++r) {
        int64_t id_val = next_rng(&rng) % 100000;
        int64_t score_val = (next_rng(&rng) % 2001) - 1000;
        int msg_len = 8 + (int)(next_rng(&rng) % 24);
        uint8_t *d = pool[r].data;
        int p = 0;

        const char *p1 = "{\"id\":";
        for (int i = 0; p1[i]; ++i) d[p++] = (uint8_t)p1[i];
        p = append_int(d, p, id_val);
        const char *p2 = ",\"v\":";
        for (int i = 0; p2[i]; ++i) d[p++] = (uint8_t)p2[i];
        p = append_int(d, p, score_val);
        const char *p3 = ",\"m\":\"";
        for (int i = 0; p3[i]; ++i) d[p++] = (uint8_t)p3[i];

        for (int j = 0; j < msg_len; ++j) {
            int64_t t = next_rng(&rng) % 100;
            if (t < 6) {
                d[p++] = '\\';
                d[p++] = esc_chars[next_rng(&rng) & 7];
            } else if (t < 11) {
                d[p++] = (uint8_t)(next_rng(&rng) & 0x1F);
            } else if (t < 16) {
                d[p++] = 0xC3;
                d[p++] = (uint8_t)(0x80 + (next_rng(&rng) & 0x3F));
            } else if (t < 24) {
                d[p++] = punct_chars[next_rng(&rng) & 7];
            } else if (t < 42) {
                d[p++] = (uint8_t)('0' + (next_rng(&rng) % 10));
            } else {
                int64_t c = next_rng(&rng) % 52;
                d[p++] = (uint8_t)(c < 26 ? ('a' + c) : ('A' + (c - 26)));
            }
        }
        d[p++] = '"';
        d[p++] = '}';
        pool[r].len = p;
    }
}

int main(int argc, char **argv) {
    int64_t n = (argc > 1) ? atoll(argv[1]) : 1000000LL;
    Record *pool = (Record *)malloc(POOL_SIZE * sizeof(Record));
    if (!pool) {
        return 1;
    }
    build_pool(pool);

    int64_t esc_needed = 0;
    int64_t esc_seqs = 0;
    int64_t tokens = 0;
    int64_t out_bytes = 0;
    int64_t val_sum = 0;
    uint64_t chk = 0;
    const uint64_t mask56 = UINT64_C(0x00FFFFFFFFFFFFFF);

    for (int64_t i = 0; i < n; ++i) {
        const Record *rec = &pool[((i * 131) + (i >> 4)) & 2047];
        const uint8_t *d = rec->data;
        const int len = rec->len;

        int in_str = 0;
        int escaped = 0;
        int in_num = 0;
        int num_neg = 0;
        int64_t num_acc = 0;
        uint64_t rchk = 0;

        for (int j = 0; j < len; ++j) {
            uint8_t b = d[j];
            int cls = classify_byte(b);
            rchk = (rchk * 31 + (uint64_t)cls) & mask56;

            if (in_str) {
                if (escaped) {
                    escaped = 0;
                    out_bytes += 1;
                } else if (cls == 1) {
                    in_str = 0;
                } else if (cls == 2) {
                    escaped = 1;
                    esc_seqs += 1;
                    esc_needed += 1;
                    out_bytes += 2;
                } else if (cls == 3) {
                    esc_needed += 1;
                    out_bytes += 2;
                } else if (cls == 4) {
                    esc_needed += 1;
                    out_bytes += 6;
                } else {
                    out_bytes += 1;
                }
            } else {
                if (cls == 7) {
                    if (!in_num) {
                        in_num = 1;
                        num_neg = 0;
                        num_acc = (int64_t)(b - '0');
                    } else {
                        num_acc = num_acc * 10 + (int64_t)(b - '0');
                    }
                } else if (cls == 8 && !in_num) {
                    in_num = 1;
                    num_neg = 1;
                    num_acc = 0;
                } else {
                    if (in_num) {
                        val_sum += num_neg ? -num_acc : num_acc;
                        in_num = 0;
                    }
                    if (cls == 1) {
                        in_str = 1;
                    } else if (cls == 5) {
                        tokens += 1;
                    }
                }
            }
        }
        if (in_num) {
            val_sum += num_neg ? -num_acc : num_acc;
        }
        chk = (chk * 131 + rchk + (uint64_t)(i & 255)) & mask56;
    }

    printf(
        "records=%" PRId64 " esc_needed=%" PRId64 " esc_seqs=%" PRId64
        " tokens=%" PRId64 " out_bytes=%" PRId64 " val_sum=%" PRId64
        " chk=%014" PRIx64 "\n",
        n, esc_needed, esc_seqs, tokens, out_bytes, val_sum, chk
    );
    free(pool);
    return 0;
}
