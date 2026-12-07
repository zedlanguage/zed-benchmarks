// word_freq_hash - Deterministic synthetic corpus hashing, lowercasing, and top-K sort (Go).
// Usage: word_freq_hash [N] (default N = 500000)

package main

import (
	"fmt"
	"os"
	"sort"
	"strconv"
)

func nextRng(state *int64) int64 {
	*state = (*state*1103515245 + 12345) & 0x7FFFFFFF
	return *state
}

func generateCorpus(nWords int) []byte {
	delims := [8]byte{',', '.', ';', ':', '!', '?', '\n', ' '}
	buf := make([]byte, 0, nWords*10)
	var rng int64 = 123456789

	for i := 0; i < nWords; i++ {
		r1 := nextRng(&rng) % 100
		var w int64
		if r1 < 50 {
			w = nextRng(&rng) % 32
		} else if r1 < 85 {
			w = 32 + (nextRng(&rng) % 256)
		} else {
			w = 288 + (nextRng(&rng) % 3808)
		}
		wlen := 4 + int(w%6)
		c1 := nextRng(&rng)
		c2 := nextRng(&rng)
		d := nextRng(&rng)
		capFirst := (c1 & 3) == 0
		capAll := (c2 & 7) == 0

		wh := w + 1
		for k := 0; k < wlen; k++ {
			v := nextRng(&wh)
			ch := byte('a' + ((v >> 16) % 26))
			if capAll || (capFirst && k == 0) {
				ch -= 32
			}
			buf = append(buf, ch)
		}
		sep := delims[d&7]
		buf = append(buf, sep)
		if sep != ' ' && sep != '\n' {
			buf = append(buf, ' ')
		}
	}
	return buf
}

type wordCount struct {
	word  string
	count int64
}

func main() {
	nWords := 500000
	if len(os.Args) > 1 {
		if v, err := strconv.Atoi(os.Args[1]); err == nil {
			nWords = v
		}
	}
	buf := generateCorpus(nWords)

	counts := make(map[string]int64, 8192)
	var totalWords int64
	var word [16]byte
	wlen := 0

	for _, b := range buf {
		if (b >= 'a' && b <= 'z') || (b >= 'A' && b <= 'Z') {
			if b >= 'A' && b <= 'Z' {
				b += 32
			}
			word[wlen] = b
			wlen++
		} else if wlen > 0 {
			counts[string(word[:wlen])]++
			totalWords++
			wlen = 0
		}
	}
	if wlen > 0 {
		counts[string(word[:wlen])]++
		totalWords++
	}

	items := make([]wordCount, 0, len(counts))
	for w, c := range counts {
		items = append(items, wordCount{word: w, count: c})
	}
	sort.Slice(items, func(i, j int) bool {
		if items[i].count != items[j].count {
			return items[i].count > items[j].count
		}
		return items[i].word < items[j].word
	})

	fmt.Printf("words=%d unique=%d\n", totalWords, len(items))
	top := 10
	if len(items) < top {
		top = len(items)
	}
	for i := 0; i < top; i++ {
		fmt.Printf("%d:%s=%d\n", i+1, items[i].word, items[i].count)
	}
}
