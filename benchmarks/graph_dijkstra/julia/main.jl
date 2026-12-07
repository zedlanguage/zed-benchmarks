# graph_dijkstra - Deterministic sparse weighted directed graph shortest paths
# using CSR adjacency lists and a binary min-heap priority queue (Julia).
# Usage: julia -O3 main.jl [N] (default N = 100000)

using Printf

const INF_DIST = Int64(1_000_000_000_000_000_000)
const MASK56 = UInt64(0x00FFFFFFFFFFFFFF)

@inline function next_rng(state::Int64)::Int64
    return (state * Int64(1103515245) + Int64(12345)) & Int64(0x7FFFFFFF)
end

mutable struct MinHeap
    dists::Vector{Int64}
    nodes::Vector{Int32}
    len::Int
end

function MinHeap(cap::Int)
    c = max(16, cap)
    return MinHeap(Vector{Int64}(undef, c), Vector{Int32}(undef, c), 0)
end

function heap_push!(h::MinHeap, d::Int64, node::Int32)
    h.len += 1
    if h.len > length(h.dists)
        nc = length(h.dists) * 2
        resize!(h.dists, nc)
        resize!(h.nodes, nc)
    end
    i = h.len
    @inbounds while i > 1
        p = i >> 1
        if h.dists[p] <= d
            break
        end
        h.dists[i] = h.dists[p]
        h.nodes[i] = h.nodes[p]
        i = p
    end
    @inbounds begin
        h.dists[i] = d
        h.nodes[i] = node
    end
end

function heap_pop!(h::MinHeap)::Tuple{Int64, Int32}
    @inbounds begin
        top_d = h.dists[1]
        top_n = h.nodes[1]
        n = h.len - 1
        h.len = n
        if n == 0
            return (top_d, top_n)
        end
        last_d = h.dists[n + 1]
        last_n = h.nodes[n + 1]
        i = 1
        while true
            l = i << 1
            if l > n
                break
            end
            r = l + 1
            best = (r <= n && h.dists[r] < h.dists[l]) ? r : l
            if last_d <= h.dists[best]
                break
            end
            h.dists[i] = h.dists[best]
            h.nodes[i] = h.nodes[best]
            i = best
        end
        h.dists[i] = last_d
        h.nodes[i] = last_n
        return (top_d, top_n)
    end
end

function run_once(n::Int)
    edges = n * 4
    to = Vector{Int32}(undef, edges)
    wt = Vector{Int32}(undef, edges)
    dist = fill(INF_DIST, n)

    rng = Int64(42)
    n64 = Int64(n)
    @inbounds for u in 0:(n - 1)
        base = u * 4 + 1
        rng = next_rng(rng)
        to[base] = Int32((u + 1) % n)
        wt[base] = Int32(1 + (rng % 1000))
        for e in 1:3
            rng = next_rng(rng)
            v = Int(rng % n64)
            if v == u
                v = (u + 2) % n
            end
            rng = next_rng(rng)
            to[base + e] = Int32(v)
            wt[base + e] = Int32(1 + (rng % 1000))
        end
    end

    heap = MinHeap(n)
    dist[1] = Int64(0)
    heap_push!(heap, Int64(0), Int32(0))

    @inbounds while heap.len > 0
        d, u = heap_pop!(heap)
        ui = Int(u)
        if d > dist[ui + 1]
            continue
        end
        base = ui * 4 + 1
        for e in 0:3
            v = Int(to[base + e])
            nd = d + Int64(wt[base + e])
            if nd < dist[v + 1]
                dist[v + 1] = nd
                heap_push!(heap, nd, Int32(v))
            end
        end
    end

    reachable = Int64(0)
    max_dist = Int64(0)
    sum_dist = Int64(0)
    chk = UInt64(0)
    @inbounds for dv in dist
        if dv < INF_DIST
            reachable += 1
            if dv > max_dist
                max_dist = dv
            end
            sum_dist += dv
        end
        chk = (chk * UInt64(31) + UInt64(dv)) & MASK56
    end
    return (edges, reachable, max_dist, sum_dist, chk)
end

function main()
    n = length(ARGS) >= 1 ? parse(Int, ARGS[1]) : 100000
    warm = parse(Int, get(ENV, "ZED_BENCH_WARM_ITERS", "0"))
    for _ in 1:warm
        run_once(n)
    end
    t0 = warm > 0 ? time_ns() : UInt64(0)
    edges, reachable, max_dist, sum_dist, chk = run_once(n)
    if warm > 0
        println(stderr, "WARM_NS=", time_ns() - t0)
    end
    @printf(
        "vertices=%d edges=%d reachable=%d max_dist=%d sum_dist=%d chk=%014x\n",
        n, edges, reachable, max_dist, sum_dist, chk
    )
end

main()
