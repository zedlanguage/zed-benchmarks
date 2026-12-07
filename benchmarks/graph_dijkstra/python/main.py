"""graph_dijkstra - Deterministic sparse weighted directed graph shortest paths
using CSR adjacency lists and heapq binary min-heap priority queue (Python).
Usage: python3 main.py [N] (default N = 100000)
"""
import heapq
import sys

INF_DIST = 1_000_000_000_000_000_000
MASK56 = 0x00FFFFFFFFFFFFFF


def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 100000
    if n < 3:
        sys.exit(1)
    edges = n * 4
    to = [0] * edges
    wt = [0] * edges
    dist = [INF_DIST] * n

    rng = 42
    for u in range(n):
        base = u * 4
        rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
        to[base] = (u + 1) % n
        wt[base] = 1 + (rng % 1000)
        for e in range(1, 4):
            rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
            v = rng % n
            if v == u:
                v = (u + 2) % n
            rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
            to[base + e] = v
            wt[base + e] = 1 + (rng % 1000)

    dist[0] = 0
    heap = [(0, 0)]
    heappush = heapq.heappush
    heappop = heapq.heappop

    while heap:
        d, u = heappop(heap)
        if d > dist[u]:
            continue
        base = u * 4
        for e in range(4):
            v = to[base + e]
            nd = d + wt[base + e]
            if nd < dist[v]:
                dist[v] = nd
                heappush(heap, (nd, v))

    reachable = 0
    max_dist = 0
    sum_dist = 0
    chk = 0
    mask56 = MASK56
    for dv in dist:
        if dv < INF_DIST:
            reachable += 1
            if dv > max_dist:
                max_dist = dv
            sum_dist += dv
        chk = (chk * 31 + dv) & mask56

    print(
        f"vertices={n} edges={edges} reachable={reachable} "
        f"max_dist={max_dist} sum_dist={sum_dist} chk={chk:014x}"
    )


if __name__ == "__main__":
    main()
