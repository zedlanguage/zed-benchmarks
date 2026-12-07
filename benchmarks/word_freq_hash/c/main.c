/*
 * word_freq_hash - Deterministic synthetic corpus hashing, lowercasing, and top-K sort (C).
 * Usage: word_freq_hash [N] (default N = 500000)
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int64_t next_rng(int64_t *state) {
    *state = (*state * INT64_C(1103515245) + INT64_C(12345)) & INT64_C(0x7FFFFFFF);
    return *state;
}

static uint8_t *generate_corpus(size_t n_words, size_t *out_len) {
    static const char delims[8] = {',', '.', ';', ':', '!', '?', '\n', ' '};
    size_t cap = n_words * 12 + 64;
    uint8_t *buf = (uint8_t *)malloc(cap);
    if (!buf) {
        exit(1);
    }
    size_t len = 0;
    int64_t rng = 123456789;

    for (size_t i = 0; i < n_words; ++i) {
        int64_t r1 = next_rng(&rng) % 100;
        int64_t w;
        if (r1 < 50) {
            w = next_rng(&rng) % 32;
        } else if (r1 < 85) {
            w = 32 + (next_rng(&rng) % 256);
        } else {
            w = 288 + (next_rng(&rng) % 3808);
        }
        int wlen = 4 + (int)(w % 6);
        int64_t c1 = next_rng(&rng);
        int64_t c2 = next_rng(&rng);
        int64_t d = next_rng(&rng);
        int cap_first = (c1 & 3) == 0;
        int cap_all = (c2 & 7) == 0;

        int64_t wh = w + 1;
        for (int k = 0; k < wlen; ++k) {
            wh = next_rng(&wh);
            uint8_t ch = (uint8_t)('a' + ((wh >> 16) % 26));
            if (cap_all || (cap_first && k == 0)) {
                ch = (uint8_t)(ch - 32);
            }
            buf[len++] = ch;
        }
        char sep = delims[d & 7];
        buf[len++] = (uint8_t)sep;
        if (sep != ' ' && sep != '\n') {
            buf[len++] = (uint8_t)' ';
        }
    }
    *out_len = len;
    return buf;
}

typedef struct {
    char key[16];
    uint8_t len;
    uint64_t hash;
    int64_t count;
} Entry;

typedef struct {
    Entry *entries;
    size_t cap;
    size_t used;
} HashTable;

static void ht_init(HashTable *ht, size_t cap) {
    ht->entries = (Entry *)calloc(cap, sizeof(Entry));
    if (!ht->entries) {
        exit(1);
    }
    ht->cap = cap;
    ht->used = 0;
}

static void ht_grow(HashTable *ht) {
    size_t new_cap = ht->cap * 2;
    Entry *next = (Entry *)calloc(new_cap, sizeof(Entry));
    if (!next) {
        exit(1);
    }
    size_t mask = new_cap - 1;
    for (size_t i = 0; i < ht->cap; ++i) {
        if (ht->entries[i].count != 0) {
            size_t idx = (size_t)(ht->entries[i].hash & mask);
            while (next[idx].count != 0) {
                idx = (idx + 1) & mask;
            }
            next[idx] = ht->entries[i];
        }
    }
    free(ht->entries);
    ht->entries = next;
    ht->cap = new_cap;
}

static void ht_inc(HashTable *ht, const char *word, uint8_t len, uint64_t hash) {
    if (ht->used * 10 >= ht->cap * 7) {
        ht_grow(ht);
    }
    size_t mask = ht->cap - 1;
    size_t idx = (size_t)(hash & mask);
    for (;;) {
        Entry *e = &ht->entries[idx];
        if (e->count == 0) {
            memcpy(e->key, word, len);
            e->key[len] = '\0';
            e->len = len;
            e->hash = hash;
            e->count = 1;
            ht->used += 1;
            return;
        }
        if (e->hash == hash && e->len == len && memcmp(e->key, word, len) == 0) {
            e->count += 1;
            return;
        }
        idx = (idx + 1) & mask;
    }
}

static int cmp_entry(const void *a, const void *b) {
    const Entry *ea = *(const Entry *const *)a;
    const Entry *eb = *(const Entry *const *)b;
    if (ea->count != eb->count) {
        return (ea->count < eb->count) ? 1 : -1;
    }
    return strcmp(ea->key, eb->key);
}

int main(int argc, char **argv) {
    size_t n_words = (argc > 1) ? (size_t)strtoull(argv[1], NULL, 10) : 500000;
    size_t buf_len = 0;
    uint8_t *buf = generate_corpus(n_words, &buf_len);

    HashTable ht;
    ht_init(&ht, 16384);

    int64_t total_words = 0;
    char word[16];
    uint8_t wlen = 0;
    uint64_t h = UINT64_C(14695981039346656037);
    const uint64_t prime = UINT64_C(1099511628211);

    for (size_t i = 0; i < buf_len; ++i) {
        uint8_t b = buf[i];
        if ((b >= 'a' && b <= 'z') || (b >= 'A' && b <= 'Z')) {
            if (b >= 'A' && b <= 'Z') {
                b = (uint8_t)(b + 32);
            }
            if (wlen < 15) {
                word[wlen++] = (char)b;
                h = (h ^ (uint64_t)b) * prime;
            }
        } else if (wlen > 0) {
            ht_inc(&ht, word, wlen, h);
            total_words += 1;
            wlen = 0;
            h = UINT64_C(14695981039346656037);
        }
    }
    if (wlen > 0) {
        ht_inc(&ht, word, wlen, h);
        total_words += 1;
    }

    Entry **items = (Entry **)malloc(ht.used * sizeof(Entry *));
    if (!items) {
        return 1;
    }
    size_t k = 0;
    for (size_t i = 0; i < ht.cap; ++i) {
        if (ht.entries[i].count != 0) {
            items[k++] = &ht.entries[i];
        }
    }
    qsort(items, ht.used, sizeof(Entry *), cmp_entry);

    printf("words=%lld unique=%zu\n", (long long)total_words, ht.used);
    size_t top = ht.used < 10 ? ht.used : 10;
    for (size_t i = 0; i < top; ++i) {
        printf("%zu:%s=%lld\n", i + 1, items[i]->key, (long long)items[i]->count);
    }

    free(items);
    free(ht.entries);
    free(buf);
    return 0;
}
