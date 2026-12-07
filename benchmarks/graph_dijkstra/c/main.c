/*
 * graph_dijkstra - Deterministic sparse weighted directed graph shortest paths
 * using CSR adjacency lists and a binary min-heap priority queue (C).
 * Usage: graph_dijkstra [N] (default N = 100000)
 */
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define INF_DIST INT64_C(1000000000000000000)
#define MASK56 UINT64_C(0x00FFFFFFFFFFFFFF)

static int64_t next_rng(int64_t *state) {
    *state = (*state * INT64_C(1103515245) + INT64_C(12345)) & INT64_C(0x7FFFFFFF);
    return *state;
}

typedef struct {
    int64_t dist;
    int32_t node;
} HeapItem;

typedef struct {
    HeapItem *data;
    size_t len;
    size_t cap;
} MinHeap;

static void heap_push(MinHeap *h, int64_t dist, int32_t node) {
    if (h->len == h->cap) {
        h->cap = h->cap ? h->cap * 2 : 1024;
        h->data = (HeapItem *)realloc(h->data, h->cap * sizeof(HeapItem));
        if (!h->data) {
            exit(1);
        }
    }
    size_t i = h->len++;
    while (i > 0) {
        size_t p = (i - 1) >> 1;
        if (h->data[p].dist <= dist) {
            break;
        }
        h->data[i] = h->data[p];
        i = p;
    }
    h->data[i].dist = dist;
    h->data[i].node = node;
}

static HeapItem heap_pop(MinHeap *h) {
    HeapItem top = h->data[0];
    HeapItem last = h->data[--h->len];
    size_t i = 0;
    for (;;) {
        size_t l = (i << 1) + 1;
        if (l >= h->len) {
            break;
        }
        size_t r = l + 1;
        size_t best = (r < h->len && h->data[r].dist < h->data[l].dist) ? r : l;
        if (last.dist <= h->data[best].dist) {
            break;
        }
        h->data[i] = h->data[best];
        i = best;
    }
    if (h->len > 0) {
        h->data[i] = last;
    }
    return top;
}

int main(int argc, char **argv) {
    int32_t n = (argc > 1) ? atoi(argv[1]) : 100000;
    if (n < 3) {
        return 1;
    }
    size_t edges = (size_t)n * 4;
    int32_t *to = (int32_t *)malloc(edges * sizeof(int32_t));
    int32_t *wt = (int32_t *)malloc(edges * sizeof(int32_t));
    int64_t *dist = (int64_t *)malloc((size_t)n * sizeof(int64_t));
    if (!to || !wt || !dist) {
        return 1;
    }

    int64_t rng = 42;
    for (int32_t u = 0; u < n; ++u) {
        size_t base = (size_t)u * 4;
        to[base] = (u + 1) % n;
        wt[base] = 1 + (int32_t)(next_rng(&rng) % 1000);
        for (size_t e = 1; e < 4; ++e) {
            int32_t v = (int32_t)(next_rng(&rng) % n);
            if (v == u) {
                v = (u + 2) % n;
            }
            to[base + e] = v;
            wt[base + e] = 1 + (int32_t)(next_rng(&rng) % 1000);
        }
        dist[u] = INF_DIST;
    }

    MinHeap heap = {NULL, 0, 0};
    dist[0] = 0;
    heap_push(&heap, 0, 0);

    while (heap.len > 0) {
        HeapItem cur = heap_pop(&heap);
        int32_t u = cur.node;
        if (cur.dist > dist[u]) {
            continue;
        }
        size_t base = (size_t)u * 4;
        for (size_t e = 0; e < 4; ++e) {
            int32_t v = to[base + e];
            int64_t nd = cur.dist + (int64_t)wt[base + e];
            if (nd < dist[v]) {
                dist[v] = nd;
                heap_push(&heap, nd, v);
            }
        }
    }

    int64_t reachable = 0;
    int64_t max_dist = 0;
    int64_t sum_dist = 0;
    uint64_t chk = 0;
    for (int32_t v = 0; v < n; ++v) {
        if (dist[v] < INF_DIST) {
            reachable += 1;
            if (dist[v] > max_dist) {
                max_dist = dist[v];
            }
            sum_dist += dist[v];
        }
        chk = (chk * 31 + (uint64_t)dist[v]) & MASK56;
    }

    printf(
        "vertices=%d edges=%zu reachable=%" PRId64 " max_dist=%" PRId64
        " sum_dist=%" PRId64 " chk=%014" PRIx64 "\n",
        n, edges, reachable, max_dist, sum_dist, chk
    );

    free(heap.data);
    free(dist);
    free(wt);
    free(to);
    return 0;
}
