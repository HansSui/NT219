# Lab 4 benchmarks

## Environment (Ubuntu)

| Item | Value |
|---|---|
| CPU | 11th Gen Intel Core i5-1135G7 @ 2.40 GHz, 4 cores / 8 threads |
| RAM | 22 GiB |
| OS | Ubuntu 26.04.1 LTS, kernel 7.0.0-43-generic |
| Compiler | GCC 15.2.0, CMake Release (`-O3`) |
| OpenSSL | 4.0.2 at `$HOME/CryptoLib/lib/openssl/gcc` (`libcrypto.so.4`) |
| CMake | 4.2.3 |
| Date | 2026-11-18 |

The same source also builds and passes `ctest` 5/5 with Clang 21.1.8 and with
Ubuntu's system OpenSSL 3.5.5. Only the GCC/OpenSSL 4.0.2 run is benchmarked.

## Method

- Command:

  ```bash
  cd lab04
  OPENSSL_ROOT_DIR="$HOME/CryptoLib/lib/openssl/gcc" scripts/run_benchmarks.sh gcc
  ```

- Algorithms: SHA-256, SHA-512, SHA3-256, SHA3-512.
- Sizes: 1 MiB, 100 MiB, 1024 MiB (approximately 1 GiB).
- I/O paths: `stream` (64 KiB read buffer) and `mmap` (map once, update in
  1 MiB chunks).
- Warm-up: 1 second per combination.
- Runs per combination: 1000 (1 MiB), 100 (100 MiB), 30 (1 GiB).
- Single-threaded; no CPU pinning and no power-plan control.
- Timing: `std::chrono::steady_clock`; CPU: `std::clock`.
- MB = 10^6 bytes; 1 MiB ≈ 1.048576 MB.
- Statistics: mean, median, sample standard deviation and 95% CI
  (`1.96 * sd / sqrt(n)`).
- The three benchmark files are created once under `/tmp/hashtool_bench` and
  reused. `/tmp` is tmpfs on this host (12 GiB), so every run reads from RAM;
  these are warm-cache, CPU-bound numbers, not storage measurements.

Raw data: `output/ubuntu/benchmarks/bench_ubuntu_gcc.csv`.
Summary: `output/ubuntu/benchmarks/summary_ubuntu_gcc.csv`.
Run log: `output/ubuntu/benchmarks/bench_run_log.txt`.
Plots: `output/ubuntu/benchmarks/graphs/`.

## Interactive analysis

`analysis/benchmark_analysis.ipynb` loads the summary CSV and renders the table,
throughput ranking and the four plots interactively. It imports `load` and
`plot_metric` from `scripts/plot_bench.py`, so the notebook and the committed
PNGs use the same code. It needs Jupyter and matplotlib; pandas is not used.
The notebook source uses the current summary; saved cell outputs are cleared
to avoid presenting stale figures.

## Results (Ubuntu, GCC, OpenSSL 4.0.2)

Mean throughput with 95% confidence interval; MB = 10^6 bytes.

| Algorithm | Size | stream MB/s | mmap MB/s | mmap vs stream |
|---|---:|---:|---:|---:|
| SHA-256 | 1 MiB | 1147 ± 5 | 1125 ± 7 | -2.0% |
| SHA-256 | 100 MiB | 1042 ± 9 | 1091 ± 10 | +4.7% |
| SHA-256 | 1024 MiB | 882 ± 21 | 991 ± 38 | +12.4% |
| SHA-512 | 1 MiB | 483 ± 4 | 498 ± 3 | +3.0% |
| SHA-512 | 100 MiB | 445 ± 10 | 517 ± 4 | +16.3% |
| SHA-512 | 1024 MiB | 453 ± 11 | 504 ± 2 | +11.2% |
| SHA3-256 | 1 MiB | 311 ± 1 | 317 ± 2 | +2.0% |
| SHA3-256 | 100 MiB | 278 ± 5 | 300 ± 3 | +7.8% |
| SHA3-256 | 1024 MiB | 296 ± 7 | 283 ± 11 | -4.2% |
| SHA3-512 | 1 MiB | 177 ± 1 | 171 ± 1 | -3.8% |
| SHA3-512 | 100 MiB | 163 ± 3 | 150 ± 3 | -8.0% |
| SHA3-512 | 1024 MiB | 168 ± 4 | 175 ± 2 | +4.2% |

## Analysis

**Ranking.** SHA-256 is the fastest at every size, about 0.88–0.99 GB/s on the
1 GiB case. SHA-512 reaches 0.45–0.50 GB/s, SHA3-256 0.28–0.30 GB/s, and
SHA3-512 0.17–0.18 GB/s. The
SHA-256 advantage is not only algorithmic: OpenSSL uses the x86 SHA extensions
(`sha_ni`) for SHA-256, while SHA-3 is Keccak-f[1600] with no comparable
instruction set on this CPU.

**Stream vs mmap.** At 1 MiB the paths are close. At 100 MiB and 1 GiB, mmap
improves SHA-256 and SHA-512 throughput in this Ubuntu run, while SHA-3 varies
by algorithm and size; mmap is not uniformly faster. The difference includes
copy and page-cache effects, and the runs have no CPU pinning or frequency
control, so small gaps should not be treated as a general property of either
I/O method.

**CPU.** Every combination shows about 100% of one core. The tool hashes on the
calling thread only, so this confirms there is no hidden parallelism and that
the numbers are single-core throughput.

**Interpretation limits.** `/tmp` is tmpfs, so all reads come from RAM; these
are warm-cache, CPU-bound results and say nothing about disk throughput. The
host was shared and the CPU frequency was not pinned, so treat absolute MB/s
as indicative. The CI95 values show within-run dispersion, not run-to-run
frequency scaling.

## Ubuntu vs Windows

Both platforms have 9,040 raw measurements: four algorithms × two I/O paths ×
three sizes, with 1000/100/30 runs by size. Values below are median throughput
in MB/s, compared at 1 GiB:

| Algorithm | Ubuntu stream | Windows stream | Win/Ubuntu | Ubuntu mmap | Windows mmap | Win/Ubuntu |
|---|---:|---:|---:|---:|---:|---:|
| SHA-256 | 894.7 | 650.3 | 0.73× | 969.1 | 751.5 | 0.78× |
| SHA-512 | 445.5 | 364.1 | 0.82× | 504.1 | 339.0 | 0.67× |
| SHA3-256 | 301.7 | 158.7 | 0.53× | 278.3 | 190.1 | 0.68× |
| SHA3-512 | 174.8 | 89.1 | 0.51× | 177.1 | 88.3 | 0.50× |

Windows median throughput is lower in 23 of the 24 matched algorithm/size/I/O
cases; the exception is SHA3-512 mmap at 100 MiB (154.6 vs 149.0 MB/s, about
3.8% higher on Windows). This is an observation, not an OS-only result: the
Windows benchmark has no run-time CPU/compiler/OpenSSL/power/affinity log, and
the measurements were not made as a controlled same-host experiment.

Windows MSVC CTest (5/5) and KAT (31/31) evidence is under
`output/windows/test_results/`. The benchmark outputs are
`output/windows/benchmarks/bench_windows_msvc.csv`,
`summary_windows_msvc.csv`, and `graphs/`. Run
`scripts/build_windows.bat msvc` before `scripts/run_benchmarks.bat msvc`.
The latter prefers `py -3`; if matplotlib is unavailable it still produces the
CSV and summary but skips plots with a warning.

Regenerate the Windows-vs-Ubuntu summary and comparison charts from both
platform summaries with:

```bash
python3 scripts/plot_crossplatform.py
```

The script writes `output/compare/cross_platform_summary.csv` and the
comparison figures under `output/compare/graph/`.

## Known limits

- Warm page cache and different hosts mean the absolute MB/s values are
  indicative, not a hardware peak or an OS-only comparison.
- No pinning or frequency control: the CPU scaling governor and background
  load can shift individual runs, which is why the summary reports CI95.
- `mmap` still calls `EVP_DigestUpdate` in 1 MiB chunks; it removes the read
  copy but not the hashing cost.
- SHA-256 benefits from x86 SHA extensions in OpenSSL; SHA-3 has no comparable
  instruction set, so the gap is structural as well as algorithmic.
