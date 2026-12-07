// graph_dijkstra - Deterministic sparse weighted directed graph shortest paths
// using CSR adjacency lists and std::priority_queue binary min-heap (C++).
// Usage: graph_dijkstra [N] (default N = 100000)

#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <queue>
#include <utility>
#include <vector>

namespace {

constexpr std::int64_t kInf = INT64_C(1000000000000000000);
constexpr std::uint64_t kMask56 = UINT64_C(0x00FFFFFFFFFFFFFF);

std::int64_t next_rng(std::int64_t& state) {
    state = (state * INT64_C(1103515245) + INT64_C(12345)) & INT64_C(0x7FFFFFFF);
    return state;
}

}  // namespace

int main(int argc, char** argv) {
    const std::int32_t n = (argc > 1) ? std::atoi(argv[1]) : 100000;
    if (n < 3) {
        return 1;
    }
    const std::size_t edges = static_cast<std::size_t>(n) * 4;
    std::vector<std::int32_t> to(edges);
    std::vector<std::int32_t> wt(edges);
    std::vector<std::int64_t> dist(static_cast<std::size_t>(n), kInf);

    std::int64_t rng = 42;
    for (std::int32_t u = 0; u < n; ++u) {
        const std::size_t base = static_cast<std::size_t>(u) * 4;
        to[base] = (u + 1) % n;
        wt[base] = 1 + static_cast<std::int32_t>(next_rng(rng) % 1000);
        for (std::size_t e = 1; e < 4; ++e) {
            std::int32_t v = static_cast<std::int32_t>(next_rng(rng) % n);
            if (v == u) {
                v = (u + 2) % n;
            }
            to[base + e] = v;
            wt[base + e] = 1 + static_cast<std::int32_t>(next_rng(rng) % 1000);
        }
    }

    using Entry = std::pair<std::int64_t, std::int32_t>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> heap;
    dist[0] = 0;
    heap.emplace(0, 0);

    while (!heap.empty()) {
        const auto [d, u] = heap.top();
        heap.pop();
        if (d > dist[static_cast<std::size_t>(u)]) {
            continue;
        }
        const std::size_t base = static_cast<std::size_t>(u) * 4;
        for (std::size_t e = 0; e < 4; ++e) {
            const std::int32_t v = to[base + e];
            const std::int64_t nd = d + static_cast<std::int64_t>(wt[base + e]);
            if (nd < dist[static_cast<std::size_t>(v)]) {
                dist[static_cast<std::size_t>(v)] = nd;
                heap.emplace(nd, v);
            }
        }
    }

    std::int64_t reachable = 0;
    std::int64_t max_dist = 0;
    std::int64_t sum_dist = 0;
    std::uint64_t chk = 0;
    for (std::int32_t v = 0; v < n; ++v) {
        const std::int64_t dv = dist[static_cast<std::size_t>(v)];
        if (dv < kInf) {
            reachable += 1;
            if (dv > max_dist) {
                max_dist = dv;
            }
            sum_dist += dv;
        }
        chk = (chk * 31 + static_cast<std::uint64_t>(dv)) & kMask56;
    }

    std::printf(
        "vertices=%d edges=%zu reachable=%" PRId64 " max_dist=%" PRId64
        " sum_dist=%" PRId64 " chk=%014" PRIx64 "\n",
        n, edges, reachable, max_dist, sum_dist, chk
    );
    return 0;
}
