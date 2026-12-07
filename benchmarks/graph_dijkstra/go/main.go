// graph_dijkstra - Deterministic sparse weighted directed graph shortest paths
// using CSR adjacency lists and a binary min-heap priority queue (Go).
// Usage: graph_dijkstra [N] (default N = 100000)

package main

import (
	"fmt"
	"os"
	"strconv"
)

const (
	infDist = int64(1000000000000000000)
	mask56  = uint64(0x00FFFFFFFFFFFFFF)
)

func nextRng(state *int64) int64 {
	*state = (*state*1103515245 + 12345) & 0x7FFFFFFF
	return *state
}

type heapItem struct {
	dist int64
	node int32
}

type minHeap []heapItem

func (h *minHeap) push(dist int64, node int32) {
	*h = append(*h, heapItem{dist: dist, node: node})
	s := *h
	i := len(s) - 1
	for i > 0 {
		p := (i - 1) >> 1
		if s[p].dist <= dist {
			break
		}
		s[i] = s[p]
		i = p
	}
	s[i] = heapItem{dist: dist, node: node}
}

func (h *minHeap) pop() heapItem {
	s := *h
	top := s[0]
	n := len(s) - 1
	last := s[n]
	*h = s[:n]
	if n == 0 {
		return top
	}
	i := 0
	for {
		l := (i << 1) + 1
		if l >= n {
			break
		}
		r := l + 1
		best := l
		if r < n && s[r].dist < s[l].dist {
			best = r
		}
		if last.dist <= s[best].dist {
			break
		}
		s[i] = s[best]
		i = best
	}
	s[i] = last
	return top
}

func main() {
	n := 100000
	if len(os.Args) > 1 {
		if v, err := strconv.Atoi(os.Args[1]); err == nil {
			n = v
		}
	}
	if n < 3 {
		os.Exit(1)
	}
	edges := n * 4
	to := make([]int32, edges)
	wt := make([]int32, edges)
	dist := make([]int64, n)

	var rng int64 = 42
	n64 := int64(n)
	for u := 0; u < n; u++ {
		base := u * 4
		to[base] = int32((u + 1) % n)
		wt[base] = int32(1 + (nextRng(&rng) % 1000))
		for e := 1; e < 4; e++ {
			v := int(nextRng(&rng) % n64)
			if v == u {
				v = (u + 2) % n
			}
			to[base+e] = int32(v)
			wt[base+e] = int32(1 + (nextRng(&rng) % 1000))
		}
		dist[u] = infDist
	}

	heap := make(minHeap, 0, n)
	dist[0] = 0
	heap.push(0, 0)

	for len(heap) > 0 {
		cur := heap.pop()
		u := int(cur.node)
		if cur.dist > dist[u] {
			continue
		}
		base := u * 4
		for e := 0; e < 4; e++ {
			v := int(to[base+e])
			nd := cur.dist + int64(wt[base+e])
			if nd < dist[v] {
				dist[v] = nd
				heap.push(nd, int32(v))
			}
		}
	}

	var reachable, maxDist, sumDist int64
	var chk uint64
	for _, dv := range dist {
		if dv < infDist {
			reachable++
			if dv > maxDist {
				maxDist = dv
			}
			sumDist += dv
		}
		chk = (chk*31 + uint64(dv)) & mask56
	}

	fmt.Printf(
		"vertices=%d edges=%d reachable=%d max_dist=%d sum_dist=%d chk=%014x\n",
		n, edges, reachable, maxDist, sumDist, chk,
	)
}
