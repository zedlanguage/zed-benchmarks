// binary_trees - CLBG binary tree allocation, traversal, and deallocation (Go).
// Usage: binary_trees [N] (default N = 18)

package main

import (
	"fmt"
	"os"
	"strconv"
)

type node struct {
	left  *node
	right *node
}

func makeTree(depth int) *node {
	if depth > 0 {
		return &node{
			left:  makeTree(depth - 1),
			right: makeTree(depth - 1),
		}
	}
	return &node{}
}

func checkTree(n *node) int64 {
	if n.left == nil {
		return 1
	}
	return 1 + checkTree(n.left) + checkTree(n.right)
}

func main() {
	n := 18
	if len(os.Args) > 1 {
		if v, err := strconv.Atoi(os.Args[1]); err == nil {
			n = v
		}
	}
	const minDepth = 4
	maxDepth := n
	if minDepth+2 > maxDepth {
		maxDepth = minDepth + 2
	}
	stretchDepth := maxDepth + 1

	stretch := makeTree(stretchDepth)
	fmt.Printf("stretch tree of depth %d\t check: %d\n", stretchDepth, checkTree(stretch))

	longLived := makeTree(maxDepth)

	for depth := minDepth; depth <= maxDepth; depth += 2 {
		iterations := 1 << (maxDepth - depth + minDepth)
		var check int64
		for i := 0; i < iterations; i++ {
			check += checkTree(makeTree(depth))
		}
		fmt.Printf("%d\t trees of depth %d\t check: %d\n", iterations, depth, check)
	}

	fmt.Printf("long lived tree of depth %d\t check: %d\n", maxDepth, checkTree(longLived))
}
