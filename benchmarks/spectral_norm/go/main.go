// spectral_norm - CLBG eigenvalue spectral-norm benchmark (Go).
// Usage: spectral_norm [N] (default N = 2000)

package main

import (
	"fmt"
	"math"
	"os"
	"strconv"
)

func evalA(i, j int) float64 {
	ij := i + j
	return 1.0 / float64((ij*(ij+1))/2+i+1)
}

func evalATimesU(u, au []float64) {
	n := len(u)
	for i := 0; i < n; i++ {
		sum := 0.0
		for j := 0; j < n; j++ {
			sum += evalA(i, j) * u[j]
		}
		au[i] = sum
	}
}

func evalAtTimesU(u, atu []float64) {
	n := len(u)
	for i := 0; i < n; i++ {
		sum := 0.0
		for j := 0; j < n; j++ {
			sum += evalA(j, i) * u[j]
		}
		atu[i] = sum
	}
}

func evalAtATimesU(u, atau, tmp []float64) {
	evalATimesU(u, tmp)
	evalAtTimesU(tmp, atau)
}

func main() {
	n := 2000
	if len(os.Args) > 1 {
		if v, err := strconv.Atoi(os.Args[1]); err == nil {
			n = v
		}
	}
	u := make([]float64, n)
	v := make([]float64, n)
	tmp := make([]float64, n)
	for i := range u {
		u[i] = 1.0
	}
	for iter := 0; iter < 10; iter++ {
		evalAtATimesU(u, v, tmp)
		evalAtATimesU(v, u, tmp)
	}
	vbv, vv := 0.0, 0.0
	for i := 0; i < n; i++ {
		vbv += u[i] * v[i]
		vv += v[i] * v[i]
	}
	fmt.Printf("%.9f\n", math.Sqrt(vbv/vv))
}
