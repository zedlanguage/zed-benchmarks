//! mandelbrot - CLBG Mandelbrot set bit-packed PBM checksum benchmark (Rust).
//! Usage: mandelbrot [N] (default N = 4000)

#![forbid(unsafe_code)]

fn main() {
    let n: usize = std::env::args()
        .nth(1)
        .and_then(|s| s.parse().ok())
        .unwrap_or(4000);
    let inv_n = 2.0 / (n as f64);
    let mut fnv: u64 = 14695981039346656037;
    const PRIME: u64 = 1099511628211;
    let mut total_bytes: u64 = 0;
    let mut inside: u64 = 0;

    for y in 0..n {
        let ci = inv_n * (y as f64) - 1.0;
        let mut byte_acc: u8 = 0;
        let mut bit_num: u32 = 0;

        for x in 0..n {
            let cr = inv_n * (x as f64) - 1.5;
            let (mut zr, mut zi, mut tr, mut ti) = (0.0_f64, 0.0_f64, 0.0_f64, 0.0_f64);
            for _ in 0..50 {
                zi = 2.0 * zr * zi + ci;
                zr = tr - ti + cr;
                tr = zr * zr;
                ti = zi * zi;
                if tr + ti > 4.0 {
                    break;
                }
            }
            byte_acc <<= 1;
            if tr + ti <= 4.0 {
                byte_acc |= 1;
                inside += 1;
            }
            bit_num += 1;
            if bit_num == 8 {
                fnv = (fnv ^ (byte_acc as u64)).wrapping_mul(PRIME);
                total_bytes += 1;
                byte_acc = 0;
                bit_num = 0;
            } else if x + 1 == n {
                byte_acc <<= 8 - (n & 7);
                fnv = (fnv ^ (byte_acc as u64)).wrapping_mul(PRIME);
                total_bytes += 1;
                byte_acc = 0;
                bit_num = 0;
            }
        }
    }

    println!("P4 {n} {n} bytes={total_bytes} inside={inside} fnv64={fnv:016x}");
}
