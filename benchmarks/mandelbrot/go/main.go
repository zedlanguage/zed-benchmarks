// mandelbrot - CLBG Mandelbrot set bit-packed PBM checksum benchmark (Go).
// Usage: mandelbrot [N] (default N = 4000)

package main

import (
	"fmt"
	"os"
	"strconv"
)

func main() {
	n := 4000
	if len(os.Args) > 1 {
		if v, err := strconv.Atoi(os.Args[1]); err == nil {
			n = v
		}
	}
	invN := 2.0 / float64(n)
	var fnv uint64 = 14695981039346656037
	const prime uint64 = 1099511628211
	var totalBytes uint64
	var inside uint64

	for y := 0; y < n; y++ {
		ci := invN*float64(y) - 1.0
		var byteAcc byte
		bitNum := 0

		for x := 0; x < n; x++ {
			cr := invN*float64(x) - 1.5
			zr, zi, tr, ti := 0.0, 0.0, 0.0, 0.0
			for iter := 0; iter < 50; iter++ {
				zi = 2.0*zr*zi + ci
				zr = tr - ti + cr
				tr = zr * zr
				ti = zi * zi
				if tr+ti > 4.0 {
					break
				}
			}
			byteAcc <<= 1
			if tr+ti <= 4.0 {
				byteAcc |= 1
				inside++
			}
			bitNum++
			if bitNum == 8 {
				fnv = (fnv ^ uint64(byteAcc)) * prime
				totalBytes++
				byteAcc = 0
				bitNum = 0
			} else if x == n-1 {
				byteAcc <<= uint(8 - (n & 7))
				fnv = (fnv ^ uint64(byteAcc)) * prime
				totalBytes++
				byteAcc = 0
				bitNum = 0
			}
		}
	}

	fmt.Printf("P4 %d %d bytes=%d inside=%d fnv64=%016x\n", n, n, totalBytes, inside, fnv)
}
