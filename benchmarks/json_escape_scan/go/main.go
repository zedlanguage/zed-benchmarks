// json_escape_scan - Deterministic JSON record scan, byte-class switch/LUT dispatch,
// escape length estimation, and signed integer field aggregation (Go).
// Usage: json_escape_scan [N] (default N = 1000000)

package main

import (
	"fmt"
	"os"
	"strconv"
)

const (
	poolSize = 2048
	mask56   = uint64(0x00FFFFFFFFFFFFFF)
)

func nextRng(state *int64) int64 {
	*state = (*state*1103515245 + 12345) & 0x7FFFFFFF
	return *state
}

func classifyByte(b byte) uint64 {
	switch b {
	case '"':
		return 1
	case '\\':
		return 2
	case 0x08, 0x09, 0x0A, 0x0C, 0x0D:
		return 3
	case '{', '}', '[', ']', ':', ',':
		return 5
	case ' ':
		return 6
	case '-':
		return 8
	case '_':
		return 9
	default:
		if b < 0x20 {
			return 4
		}
		if b >= '0' && b <= '9' {
			return 7
		}
		if (b >= 'A' && b <= 'Z') || (b >= 'a' && b <= 'z') {
			return 9
		}
		if b >= 0x80 {
			return 10
		}
		return 11
	}
}

func buildPool() [][]byte {
	escChars := [8]byte{'"', '\\', 'n', 't', 'r', 'b', 'f', '/'}
	punctChars := [8]byte{'{', '}', '[', ']', ':', ',', ' ', '-'}
	pool := make([][]byte, poolSize)
	var rng int64 = 987654321

	for r := 0; r < poolSize; r++ {
		idVal := nextRng(&rng) % 100000
		scoreVal := (nextRng(&rng) % 2001) - 1000
		msgLen := 8 + int(nextRng(&rng)%24)
		rec := make([]byte, 0, 96)
		rec = append(rec, `{"id":`...)
		rec = strconv.AppendInt(rec, idVal, 10)
		rec = append(rec, `,"v":`...)
		rec = strconv.AppendInt(rec, scoreVal, 10)
		rec = append(rec, `,"m":"`...)

		for j := 0; j < msgLen; j++ {
			t := nextRng(&rng) % 100
			if t < 6 {
				rec = append(rec, '\\', escChars[nextRng(&rng)&7])
			} else if t < 11 {
				rec = append(rec, byte(nextRng(&rng)&0x1F))
			} else if t < 16 {
				rec = append(rec, 0xC3, byte(0x80+(nextRng(&rng)&0x3F)))
			} else if t < 24 {
				rec = append(rec, punctChars[nextRng(&rng)&7])
			} else if t < 42 {
				rec = append(rec, byte('0'+(nextRng(&rng)%10)))
			} else {
				c := nextRng(&rng) % 52
				if c < 26 {
					rec = append(rec, byte('a'+c))
				} else {
					rec = append(rec, byte('A'+(c-26)))
				}
			}
		}
		rec = append(rec, '"', '}')
		pool[r] = rec
	}
	return pool
}

func main() {
	n := int64(1000000)
	if len(os.Args) > 1 {
		if v, err := strconv.ParseInt(os.Args[1], 10, 64); err == nil {
			n = v
		}
	}
	pool := buildPool()

	var escNeeded, escSeqs, tokens, outBytes, valSum int64
	var chk uint64

	for i := int64(0); i < n; i++ {
		rec := pool[((i*131)+(i>>4))&2047]
		inStr := false
		escaped := false
		inNum := false
		numNeg := false
		var numAcc int64
		var rchk uint64

		for _, b := range rec {
			cls := classifyByte(b)
			rchk = (rchk*31 + cls) & mask56

			if inStr {
				if escaped {
					escaped = false
					outBytes++
				} else if cls == 1 {
					inStr = false
				} else if cls == 2 {
					escaped = true
					escSeqs++
					escNeeded++
					outBytes += 2
				} else if cls == 3 {
					escNeeded++
					outBytes += 2
				} else if cls == 4 {
					escNeeded++
					outBytes += 6
				} else {
					outBytes++
				}
			} else if cls == 7 {
				if !inNum {
					inNum = true
					numNeg = false
					numAcc = int64(b - '0')
				} else {
					numAcc = numAcc*10 + int64(b-'0')
				}
			} else if cls == 8 && !inNum {
				inNum = true
				numNeg = true
				numAcc = 0
			} else {
				if inNum {
					if numNeg {
						valSum -= numAcc
					} else {
						valSum += numAcc
					}
					inNum = false
				}
				if cls == 1 {
					inStr = true
				} else if cls == 5 {
					tokens++
				}
			}
		}
		if inNum {
			if numNeg {
				valSum -= numAcc
			} else {
				valSum += numAcc
			}
		}
		chk = (chk*131 + rchk + uint64(i&255)) & mask56
	}

	fmt.Printf(
		"records=%d esc_needed=%d esc_seqs=%d tokens=%d out_bytes=%d val_sum=%d chk=%014x\n",
		n, escNeeded, escSeqs, tokens, outBytes, valSum, chk,
	)
}
