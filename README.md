# zed-benchmarks

Standalone cross-language benchmark suite comparing single-threaded performance, memory footprint, executable size, and hardware performance counters across **C, C++, Rust, Go, Java, Julia, Python, and Zed** standalone AOT executables.

## Benchmark Selection (8 Workloads Across 6+ Domains)

| Benchmark | Domain | `smoke_n` | `bench_n` | Primary Workload Characteristics |
| --- | --- | ---: | ---: | --- |
| `nbody` | Numeric (IEEE-754 `f64`) | `50,000` | `5,000,000` | Tight floating-point loops, `sqrt`, register pressure |
| `spectral_norm` | Linear algebra & cache | `200` | `2,000` | Dense matrix-vector loops, auto-vectorization, cache locality |
| `binary_trees` | Memory allocation & trees | `12` | `18` | Heap allocation, recursive traversal, RC/GC/manual deallocation |
| `mandelbrot` | Branching, SIMD & bit-packing | `400` | `4,000` | Escape-time branching, `f64` arithmetic, MSB bit-packing + FNV-1a |
| `fannkuch_redux` | Combinatorics & branching | `9` | `11` | Small-array permutation generation, prefix reversals, branch prediction |
| `word_freq_hash` | Text & hash tables | `50,000` | `500,000` | Deterministic Zipf ASCII corpus, lowercasing, hash counting, top-K sort |
| `json_escape_scan` | Parsing & switch/LUT dispatch | `50,000` | `1,000,000` | JSON state machine, 256-byte escape classification, integer field parsing |
| `graph_dijkstra` | Graphs & priority queues | `5,000` | `100,000` | Sparse CSR directed graphs (`E = 4V`), binary min-heap Dijkstra |

## Fairness & Reproducibility Rules

1. **Idiomatic, optimal single-threaded code in every language.** No reference language is artificially slowed down or restricted from standard release optimizations:
   - **C:** `gcc -O3 -march=native -flto -ffp-contract=off -std=c11 ... -lm`
   - **C++:** `g++ -O3 -march=native -flto -ffp-contract=off -std=c++20 ...` (strict IEEE-754 rounding matching ISO C11, Rust, Go, Java, Julia, and Python while preserving full `-O3 -march=native -flto` vectorization)
   - **Rust:** `rustc -C opt-level=3 -C target-cpu=native -C lto -C codegen-units=1 ...` (safe Rust with `#![forbid(unsafe_code)]`)
   - **Go:** `go build ...`
   - **Java:** `javac` + `java` (both cold process and warm steady-state JIT timing via `ZED_BENCH_WARM_ITERS`)
   - **Julia:** `julia -O3 --startup-file=no ...` (both cold process and warm steady-state JIT timing via `ZED_BENCH_WARM_ITERS`)
   - **Python:** `python3 ...` (standard library only)
   - **Zed:** `zedc build --dot-assign --strip --no-dwarf --opt speed ...` (pure `DotAssign` Zed, zero `unsafe`, `< 1 MB` stripped standalone ELF, zero compiler symbols/RPATHs)
2. **100% offline, zero external dependencies.** Every implementation builds and runs using only its language's standard library.
3. **Bit-identical canonical stdout across all 8 languages.** Every benchmark accepts a single integer CLI parameter `N` and produces deterministic stdout verified by SHA-256 across all 8 implementations (`64/64`) on both `smoke_n` and `bench_n`.
4. **Honest measurement.** `scripts/run_bench.py` supports CPU core pinning (`--pin-cores`), multi-sample median and IQR wall-clock reporting, cold vs. warm timing for JIT runtimes (Java, Julia), peak RSS via `/usr/bin/time -v`, stripped native executable size, hardware PMU counters (`instructions:u`, `cycles:u`, `branch-misses:u`, `cache-misses:u`) via `perf stat`, and Markdown report generation (`--report BENCHMARK_REPORT.md`).

## Directory Layout

```text
manifest.json                         Suite specification, flags, expected outputs & SHA-256 digests
BENCHMARK_REPORT.md                   Published pinned-core 8×8 comparative report & optimization priorities
results/bench_full.json               Raw multi-sample wall, warm-JIT, RSS, ELF size & PMU JSON baseline
benchmarks/<name>/{c,cpp,rust,go,java,julia,python,zed}/
scripts/verify_all.sh                 Build and verify 64/64 bit-identical stdout parity
scripts/run_bench.py                  Pinned-core timing, RSS, binary size, PMU & Markdown report runner
```

## Quick Start

Verify all 64 implementations build cleanly and produce bit-identical output on `smoke_n` (override `ZEDC=/path/to/zedc` if `zedc` is not on `PATH`):

```bash
bash scripts/verify_all.sh --mode smoke
```

Run separated build and pinned-core verification phases (inspect your host CPU topology with `lscpu -e` and set `PIN_CORES` to an idle physical core list, or omit `taskset` / `--pin-cores` on small or shared hosts):

```bash
PIN_CORES="0-3"
bash scripts/verify_all.sh --build-only
taskset -c "$PIN_CORES" bash scripts/verify_all.sh --run-only --mode smoke
```

Capture reproducible timing, RSS, binary size, hardware PMU metrics, and Markdown report:

```bash
python3 scripts/run_bench.py --mode smoke --samples 3 --no-build --pin-cores "$PIN_CORES" \
  --out results/smoke.json --report results/smoke_report.md
```

Run full-scale benchmarks (excluding slower interpreted runs if desired via `--langs`):

```bash
python3 scripts/run_bench.py --mode bench --samples 5 --no-build --pin-cores "$PIN_CORES" \
  --out results/bench.json --report BENCHMARK_REPORT.md
```

## License & Attribution

Licensed under the MIT License (see [`LICENSE`](LICENSE)). The five classic algorithmic kernels (`nbody`, `spectral_norm`, `binary_trees`, `mandelbrot`, and `fannkuch_redux`) follow the standard problem definitions from The Computer Language Benchmarks Game, implemented freshly in each language for consistent CLI handling and deterministic checksum output.
