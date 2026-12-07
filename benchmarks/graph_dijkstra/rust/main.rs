//! graph_dijkstra - Deterministic sparse weighted directed graph shortest paths
//! using CSR adjacency lists and BinaryHeap priority queue (Rust).
//! Usage: graph_dijkstra [N] (default N = 100000)

#![forbid(unsafe_code)]

use std::cmp::Reverse;
use std::collections::BinaryHeap;

const INF_DIST: i64 = 1_000_000_000_000_000_000;
const MASK56: u64 = 0x00FF_FFFF_FFFF_FFFF;

fn next_rng(state: &mut i64) -> i64 {
    *state = (*state * 1_103_515_245 + 12_345) & 0x7FFF_FFFF;
    *state
}

fn main() {
    let n: usize = std::env::args()
        .nth(1)
        .and_then(|s| s.parse().ok())
        .unwrap_or(100_000);
    if n < 3 {
        std::process::exit(1);
    }
    let edges = n * 4;
    let mut to = vec![0usize; edges];
    let mut wt = vec![0i64; edges];
    let mut dist = vec![INF_DIST; n];

    let mut rng: i64 = 42;
    let n64 = n as i64;
    for u in 0..n {
        let base = u * 4;
        to[base] = (u + 1) % n;
        wt[base] = 1 + (next_rng(&mut rng) % 1000);
        for e in 1..4 {
            let mut v = (next_rng(&mut rng) % n64) as usize;
            if v == u {
                v = (u + 2) % n;
            }
            to[base + e] = v;
            wt[base + e] = 1 + (next_rng(&mut rng) % 1000);
        }
    }

    let mut heap: BinaryHeap<Reverse<(i64, usize)>> = BinaryHeap::with_capacity(n);
    dist[0] = 0;
    heap.push(Reverse((0, 0)));

    while let Some(Reverse((d, u))) = heap.pop() {
        if d > dist[u] {
            continue;
        }
        let base = u * 4;
        for e in 0..4 {
            let v = to[base + e];
            let nd = d + wt[base + e];
            if nd < dist[v] {
                dist[v] = nd;
                heap.push(Reverse((nd, v)));
            }
        }
    }

    let mut reachable: i64 = 0;
    let mut max_dist: i64 = 0;
    let mut sum_dist: i64 = 0;
    let mut chk: u64 = 0;
    for &dv in &dist {
        if dv < INF_DIST {
            reachable += 1;
            if dv > max_dist {
                max_dist = dv;
            }
            sum_dist += dv;
        }
        chk = (chk * 31 + (dv as u64)) & MASK56;
    }

    println!(
        "vertices={n} edges={edges} reachable={reachable} max_dist={max_dist} sum_dist={sum_dist} chk={chk:014x}"
    );
}
