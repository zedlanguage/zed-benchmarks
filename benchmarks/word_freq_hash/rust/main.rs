//! word_freq_hash - Deterministic synthetic corpus hashing, lowercasing, and top-K sort (Rust).
//! Usage: word_freq_hash [N] (default N = 500000)

#![forbid(unsafe_code)]

use std::collections::HashMap;

fn next_rng(state: &mut i64) -> i64 {
    *state = (*state * 1_103_515_245 + 12_345) & 0x7FFF_FFFF;
    *state
}

fn generate_corpus(n_words: usize) -> Vec<u8> {
    const DELIMS: [u8; 8] = [b',', b'.', b';', b':', b'!', b'?', b'\n', b' '];
    let mut buf = Vec::with_capacity(n_words * 10);
    let mut rng: i64 = 123_456_789;

    for _ in 0..n_words {
        let r1 = next_rng(&mut rng) % 100;
        let w = if r1 < 50 {
            next_rng(&mut rng) % 32
        } else if r1 < 85 {
            32 + (next_rng(&mut rng) % 256)
        } else {
            288 + (next_rng(&mut rng) % 3808)
        };
        let wlen = 4 + (w % 6) as usize;
        let c1 = next_rng(&mut rng);
        let c2 = next_rng(&mut rng);
        let d = next_rng(&mut rng);
        let cap_first = (c1 & 3) == 0;
        let cap_all = (c2 & 7) == 0;

        let mut wh = w + 1;
        for k in 0..wlen {
            let v = next_rng(&mut wh);
            let mut ch = b'a' + ((v >> 16) % 26) as u8;
            if cap_all || (cap_first && k == 0) {
                ch -= 32;
            }
            buf.push(ch);
        }
        let sep = DELIMS[(d & 7) as usize];
        buf.push(sep);
        if sep != b' ' && sep != b'\n' {
            buf.push(b' ');
        }
    }
    buf
}

fn main() {
    let n_words: usize = std::env::args()
        .nth(1)
        .and_then(|s| s.parse().ok())
        .unwrap_or(500_000);
    let buf = generate_corpus(n_words);

    let mut counts: HashMap<Vec<u8>, u64> = HashMap::with_capacity(8192);
    let mut total_words: u64 = 0;
    let mut word = Vec::with_capacity(16);

    for &b in &buf {
        if b.is_ascii_alphabetic() {
            word.push(b.to_ascii_lowercase());
        } else if !word.is_empty() {
            if let Some(c) = counts.get_mut(&word) {
                *c += 1;
            } else {
                counts.insert(word.clone(), 1);
            }
            total_words += 1;
            word.clear();
        }
    }
    if !word.is_empty() {
        if let Some(c) = counts.get_mut(&word) {
            *c += 1;
        } else {
            counts.insert(word, 1);
        }
        total_words += 1;
    }

    let mut items: Vec<(String, u64)> = counts
        .into_iter()
        .map(|(k, v)| (String::from_utf8(k).unwrap_or_default(), v))
        .collect();
    items.sort_unstable_by(|a, b| b.1.cmp(&a.1).then_with(|| a.0.cmp(&b.0)));

    println!("words={} unique={}", total_words, items.len());
    for (i, (w, c)) in items.iter().take(10).enumerate() {
        println!("{}:{w}={c}", i + 1);
    }
}
