//! json_escape_scan - Deterministic JSON record scan, byte-class switch/LUT dispatch,
//! escape length estimation, and signed integer field aggregation (Rust).
//! Usage: json_escape_scan [N] (default N = 1000000)

#![forbid(unsafe_code)]

const POOL_SIZE: usize = 2048;
const MASK56: u64 = 0x00FF_FFFF_FFFF_FFFF;

fn next_rng(state: &mut i64) -> i64 {
    *state = (*state * 1_103_515_245 + 12_345) & 0x7FFF_FFFF;
    *state
}

#[inline(always)]
fn classify_byte(b: u8) -> u64 {
    match b {
        b'"' => 1,
        b'\\' => 2,
        0x08 | 0x09 | 0x0A | 0x0C | 0x0D => 3,
        0x00..=0x1F => 4,
        b'{' | b'}' | b'[' | b']' | b':' | b',' => 5,
        b' ' => 6,
        b'0'..=b'9' => 7,
        b'-' => 8,
        b'A'..=b'Z' | b'a'..=b'z' | b'_' => 9,
        0x80..=0xFF => 10,
        _ => 11,
    }
}

fn build_pool() -> Vec<Vec<u8>> {
    const ESC_CHARS: [u8; 8] = [b'"', b'\\', b'n', b't', b'r', b'b', b'f', b'/'];
    const PUNCT_CHARS: [u8; 8] = [b'{', b'}', b'[', b']', b':', b',', b' ', b'-'];
    let mut pool = Vec::with_capacity(POOL_SIZE);
    let mut rng: i64 = 987_654_321;

    for _ in 0..POOL_SIZE {
        let id_val = next_rng(&mut rng) % 100_000;
        let score_val = (next_rng(&mut rng) % 2001) - 1000;
        let msg_len = 8 + (next_rng(&mut rng) % 24) as usize;
        let mut rec = format!("{{\"id\":{id_val},\"v\":{score_val},\"m\":\"").into_bytes();
        rec.reserve(msg_len * 2 + 4);

        for _ in 0..msg_len {
            let t = next_rng(&mut rng) % 100;
            if t < 6 {
                rec.push(b'\\');
                rec.push(ESC_CHARS[(next_rng(&mut rng) & 7) as usize]);
            } else if t < 11 {
                rec.push((next_rng(&mut rng) & 0x1F) as u8);
            } else if t < 16 {
                rec.push(0xC3);
                rec.push((0x80 + (next_rng(&mut rng) & 0x3F)) as u8);
            } else if t < 24 {
                rec.push(PUNCT_CHARS[(next_rng(&mut rng) & 7) as usize]);
            } else if t < 42 {
                rec.push(b'0' + (next_rng(&mut rng) % 10) as u8);
            } else {
                let c = next_rng(&mut rng) % 52;
                rec.push(if c < 26 {
                    b'a' + c as u8
                } else {
                    b'A' + (c - 26) as u8
                });
            }
        }
        rec.push(b'"');
        rec.push(b'}');
        pool.push(rec);
    }
    pool
}

fn main() {
    let n: usize = std::env::args()
        .nth(1)
        .and_then(|s| s.parse().ok())
        .unwrap_or(1_000_000);
    let pool = build_pool();

    let mut esc_needed: i64 = 0;
    let mut esc_seqs: i64 = 0;
    let mut tokens: i64 = 0;
    let mut out_bytes: i64 = 0;
    let mut val_sum: i64 = 0;
    let mut chk: u64 = 0;

    for i in 0..n {
        let rec = &pool[((i * 131) + (i >> 4)) & 2047];
        let mut in_str = false;
        let mut escaped = false;
        let mut in_num = false;
        let mut num_neg = false;
        let mut num_acc: i64 = 0;
        let mut rchk: u64 = 0;

        for &b in rec {
            let cls = classify_byte(b);
            rchk = (rchk * 31 + cls) & MASK56;

            if in_str {
                if escaped {
                    escaped = false;
                    out_bytes += 1;
                } else if cls == 1 {
                    in_str = false;
                } else if cls == 2 {
                    escaped = true;
                    esc_seqs += 1;
                    esc_needed += 1;
                    out_bytes += 2;
                } else if cls == 3 {
                    esc_needed += 1;
                    out_bytes += 2;
                } else if cls == 4 {
                    esc_needed += 1;
                    out_bytes += 6;
                } else {
                    out_bytes += 1;
                }
            } else if cls == 7 {
                if !in_num {
                    in_num = true;
                    num_neg = false;
                    num_acc = (b - b'0') as i64;
                } else {
                    num_acc = num_acc * 10 + (b - b'0') as i64;
                }
            } else if cls == 8 && !in_num {
                in_num = true;
                num_neg = true;
                num_acc = 0;
            } else {
                if in_num {
                    val_sum += if num_neg { -num_acc } else { num_acc };
                    in_num = false;
                }
                if cls == 1 {
                    in_str = true;
                } else if cls == 5 {
                    tokens += 1;
                }
            }
        }
        if in_num {
            val_sum += if num_neg { -num_acc } else { num_acc };
        }
        chk = (chk * 131 + rchk + ((i & 255) as u64)) & MASK56;
    }

    println!(
        "records={n} esc_needed={esc_needed} esc_seqs={esc_seqs} tokens={tokens} out_bytes={out_bytes} val_sum={val_sum} chk={chk:014x}"
    );
}
