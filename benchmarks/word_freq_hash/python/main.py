"""word_freq_hash - Deterministic synthetic corpus hashing, lowercasing, and top-K sort (Python).
Usage: python3 main.py [N] (default N = 500000)
"""
from collections import Counter
import sys

DELIMS = b",.;:!?\n "
PUNCT_TABLE = bytes.maketrans(b",.;:!?ABCDEFGHIJKLMNOPQRSTUVWXYZ", b"      abcdefghijklmnopqrstuvwxyz")


def generate_corpus(n_words):
    vocab_lo = []
    vocab_cap = []
    vocab_up = []
    for w in range(4096):
        wlen = 4 + (w % 6)
        wh = w + 1
        chars = []
        for _ in range(wlen):
            wh = (wh * 1103515245 + 12345) & 0x7FFFFFFF
            chars.append(97 + ((wh >> 16) % 26))
        raw = bytes(chars)
        vocab_lo.append(raw)
        vocab_cap.append(bytes([raw[0] - 32]) + raw[1:])
        vocab_up.append(raw.upper())

    seps = [
        bytes([d]) if d in (32, 10) else bytes([d, 32])
        for d in DELIMS
    ]
    parts = []
    append = parts.append
    rng = 123456789

    for _ in range(n_words):
        rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
        r1 = rng % 100
        rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
        if r1 < 50:
            w = rng % 32
        elif r1 < 85:
            w = 32 + (rng % 256)
        else:
            w = 288 + (rng % 3808)
        rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
        c1 = rng
        rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
        c2 = rng
        rng = (rng * 1103515245 + 12345) & 0x7FFFFFFF
        d = rng

        if (c2 & 7) == 0:
            append(vocab_up[w])
        elif (c1 & 3) == 0:
            append(vocab_cap[w])
        else:
            append(vocab_lo[w])
        append(seps[d & 7])

    return b"".join(parts)


def main():
    n_words = int(sys.argv[1]) if len(sys.argv) > 1 else 500000
    buf = generate_corpus(n_words)
    tokens = buf.translate(PUNCT_TABLE).split()
    counts = Counter(tokens)
    total_words = len(tokens)
    items = sorted(counts.items(), key=lambda kv: (-kv[1], kv[0]))

    print(f"words={total_words} unique={len(items)}")
    for idx, (word, count) in enumerate(items[:10], 1):
        print(f"{idx}:{word.decode('ascii')}={count}")


if __name__ == "__main__":
    main()
