//! spectral_norm - CLBG eigenvalue spectral-norm benchmark (Rust).
//! Usage: spectral_norm [N] (default N = 2000)

#![forbid(unsafe_code)]

#[inline(always)]
fn eval_a(i: usize, j: usize) -> f64 {
    let ij = i + j;
    1.0 / ((ij * (ij + 1)) / 2 + i + 1) as f64
}

fn eval_a_times_u(u: &[f64], au: &mut [f64]) {
    for (i, slot) in au.iter_mut().enumerate() {
        let mut sum = 0.0;
        for (j, &uj) in u.iter().enumerate() {
            sum += eval_a(i, j) * uj;
        }
        *slot = sum;
    }
}

fn eval_at_times_u(u: &[f64], atu: &mut [f64]) {
    for (i, slot) in atu.iter_mut().enumerate() {
        let mut sum = 0.0;
        for (j, &uj) in u.iter().enumerate() {
            sum += eval_a(j, i) * uj;
        }
        *slot = sum;
    }
}

fn eval_ata_times_u(u: &[f64], atau: &mut [f64], tmp: &mut [f64]) {
    eval_a_times_u(u, tmp);
    eval_at_times_u(tmp, atau);
}

fn main() {
    let n: usize = std::env::args()
        .nth(1)
        .and_then(|s| s.parse().ok())
        .unwrap_or(2000);
    let mut u = vec![1.0_f64; n];
    let mut v = vec![0.0_f64; n];
    let mut tmp = vec![0.0_f64; n];
    for _ in 0..10 {
        eval_ata_times_u(&u, &mut v, &mut tmp);
        eval_ata_times_u(&v, &mut u, &mut tmp);
    }
    let mut vbv = 0.0;
    let mut vv = 0.0;
    for (&ui, &vi) in u.iter().zip(v.iter()) {
        vbv += ui * vi;
        vv += vi * vi;
    }
    println!("{:.9}", (vbv / vv).sqrt());
}
