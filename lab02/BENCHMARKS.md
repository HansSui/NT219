# Lab 2 — AES-128 CTR Mode Benchmarks

Benchmark suite for AES-128 CTR throughput and latency in pure C++.

## Matrix

- **Mode:** `ctr` (AES-128, NIST SP 800-38A)
- **Required sizes:**
  - `1048576` bytes (1 MiB) — cache-resident
  - `104857600` bytes (100 MiB) — exceeds L3
  - `1073741824` bytes (1 GiB) — sustained large-buffer run
- **Runs (chosen):** 1 MiB = 30, 100 MiB = 100, 1 GiB = 30.
  Both large cases satisfy the course's N >= 30 rule. The blueprint's nominal
  1000/500/50 is available with `RUNS_1MB=1000 RUNS_100MB=500 RUNS_1GB=50`;
  override with `RUNS`, `RUNS_1MB`, `RUNS_100MB`, `RUNS_1GB`.
- **Ops per run (chosen):** 1 MiB = 1000, 100 MiB = 1, 1 GiB = 1.
- **Warm-up:** wall-clock, default 1.0 s (`--warmup`, `WARMUP=...`). The
  warm-up uses at most the first 1 MiB so a 1 GiB case is not delayed by a
  minute-long warm-up.
- **Threads:** both scripts default to `THREADS=4` and pass `--threads 4`.
  Override with `THREADS=1` for a single-thread baseline. Windows defaults to
  `PIN_MASK=F` (logical CPUs 0-3) for 4 threads and `PIN_MASK=4` for a
  single thread; set `PIN_MASK=0` to disable pinning. Linux users should set
  `PIN_CPU=0-3` (or another set of four distinct cores); pinning 4 threads
  to one CPU gives no speedup.
- **CPU control:** Linux script pins to `${PIN_CPU:-0}` with `taskset` when
  available and records the governor. Windows script selects the High
  Performance power plan, runs with `start /high /affinity`, and restores the
  previous plan afterward. The Windows CSV has no metadata columns, so the
  run-time plan/affinity/priority must be kept in a separate console log.
- **Output:** one CSV per size; both scripts are console-only now.
- **Progress:** `--verbose` prints `progress:` lines to stderr with run count,
  percentage, elapsed time and ETA, then a final `bench: completed ...` line.
  Both benchmark scripts pass `--verbose` automatically; progress is not added
  to the CSV.

### Actual committed data vs documented matrix

Ubuntu CSVs were measured on 2026-11-05 with GCC 15.2; Windows CSVs were
measured on 2026-11-10 with MSVC 19.51:

| Platform | Size | Committed rows | Blueprint nominal | Notes |
|---|---|---:|---:|---|
| Ubuntu GCC 15.2 | 1 MiB | 1000 | 1000 | 4 threads, CPUs 0-3, `performance`; CV 14.4% |
| Ubuntu GCC 15.2 | 100 MiB | 100 | 500 | 4 threads, CPUs 0-3; CV 5.4% |
| Ubuntu GCC 15.2 | 1 GiB | 30 | 50 | 4 threads, CPUs 0-3; CV 4.0% |
| Windows MSVC 19.51 | 1 MiB | 1000 | 1000 | 4 threads; CV 12.0% |
| Windows MSVC 19.51 | 100 MiB | 100 | 500 | 4 threads; CV 6.4% |
| Windows MSVC 19.51 | 1 GiB | 30 | 50 | 4 threads; CV 8.4% |

The recorded matrix is 1000/100/30. Both 100 MiB/100 and 1 GiB/30 are inside
the course's “N >= 30” band, so the data is usable for observation; the
blueprint's 500/50 is a nominal target, not the chosen run. Ubuntu now uses
the current warm-up/thread/pinning protocol. Windows has no run-time
environment log, so treat power/affinity/thread details as unverified from the
CSV alone. See `output/windows/benchmarks/AUDIT.md`.

Committed Windows means: **6.580 / 6.444 / 8.644 MiB/s** encrypt and
**6.605 / 6.455 / 8.574 MiB/s** decrypt for 1 MiB / 100 MiB / 1 GiB. CVs are
12.0% / 6.4% / 8.4% encrypt and 12.1% / 6.9% / 8.0% decrypt;
`summary_robust.csv` marks all three `ok` with zero outliers. The 1 GiB point
is faster than 100 MiB in this run, which is a host/affinity artifact rather
than a code property; quote medians with the CV caveat.

## CSV format

```csv
run,mode,size_bytes,ops,encrypt_us,decrypt_us,throughput_encrypt_MBps,throughput_decrypt_MBps
```

- `run`: iteration index (0..N-1)
- `mode`: always `ctr`
- `size_bytes`: payload size
- `ops`: encryptions and decryptions per run
- `encrypt_us`, `decrypt_us`: average wall-clock microseconds per operation
- `throughput_*_MBps`: MiB/s (the code divides by `1024 * 1024`)

## Console output

`scripts/run_benchmarks.sh` mirrors the Windows batch script: it prints the
matrix, each command and the `--verbose` progress to the console, and writes
only the per-size CSVs plus the summary. It creates **no** `.log` or
environment file. Old `.log` files, if present, are from the earlier script.

The script sets the `performance` governor via `sudo -n cpupower` when that
is possible and restores the previous governor on exit; otherwise it prints a
warning and continues. The governor is not written to a file, so capture the
console if you need run-time evidence.

Environment overrides: `BENCH_1GB=0` skips 1 GiB, `OUT_DIR=...` changes the
output directory, `WARMUP=2` changes the warm-up, `THREADS=4` sets worker
threads, `PIN_CPU=0-3` pins to four logical CPUs and `PIN_CPU=none` disables
pinning. `RUNS`, `RUNS_1MB`, `RUNS_100MB` or `RUNS_1GB` override the counts.

## Run

### Ubuntu

```bash
cd lab02
scripts/build_linux.sh gcc
THREADS=4 PIN_CPU=0-3 scripts/run_benchmarks.sh gcc

# Quick run without 1 GiB:
THREADS=4 PIN_CPU=0-3 BENCH_1GB=0 scripts/run_benchmarks.sh gcc

# Blueprint nominal 1000/500/50, if ever needed:
THREADS=4 PIN_CPU=0-3 RUNS_100MB=500 RUNS_1GB=50 \
  scripts/run_benchmarks.sh gcc

# Statistics and one combined summary plot:
python3 scripts/summarize_bench.py --dir output/ubuntu/benchmarks
python3 scripts/plot_bench.py output/ubuntu/benchmarks/bench_ubuntu_gcc_ctr_*.csv \
  --out-dir output/ubuntu/benchmarks/graphs --platform ubuntu-gcc

# Own vs OpenSSL median-throughput comparison (Ubuntu + Windows):
python3 scripts/plot_compare.py
```

The script tries `sudo -n cpupower frequency-set -g performance` and restores
the previous governor on exit. If that is not permitted it prints a warning;
then set it manually and record the limitation:

```bash
sudo cpupower frequency-set -g performance
# ... run benchmarks ...
sudo cpupower frequency-set -g powersave
```

### Windows

From a “x64 Native Tools Command Prompt for VS”:

```bat
cd lab02
scripts\build_windows.bat msvc
scripts\run_benchmarks.bat msvc
python scripts\summarize_bench.py --dir output\windows\benchmarks
```

The batch file runs the chosen 1 MiB/1000, 100 MiB/100 and 1 GiB/30 matrix,
selects High Performance, uses `start /high /affinity`, and passes
`--threads 4`. Override with `RUNS`, `RUNS_1MB`, `RUNS_100MB`, `RUNS_1GB`,
`WARMUP`, `THREADS`, `PIN_MASK`, or `PRIORITY`.

The committed Windows run matches these chosen counts but has no environment
log.

## Ubuntu vs Windows comparison

The table compares robust median throughput (`summary_robust.csv`) for the
same software AES-CTR implementation and payload sizes:

Regenerate the matched comparison CSV and throughput/latency charts from the
Ubuntu and Windows robust summaries:

```bash
python3 scripts/plot_crossplatform.py
```

Outputs are `output/compare/cross_platform_summary.csv` and
`output/compare/graph/`. The chart ratios and CSV compare Windows / Ubuntu;
throughput above 1 means Windows is faster, while latency above 1 means
Windows is slower.

| Payload | Ubuntu GCC enc/dec (MiB/s) | Windows MSVC enc/dec (MiB/s) | Windows / Ubuntu enc/dec |
|---|---:|---:|---:|
| 1 MiB | 65.260 / 65.205 | 6.890 / 6.920 | 0.106 / 0.106 |
| 100 MiB | 46.725 / 46.755 | 6.385 / 6.350 | 0.137 / 0.136 |
| 1 GiB | 45.810 / 46.240 | 8.460 / 8.325 | 0.185 / 0.180 |

In these recorded runs, Windows throughput is lower at every size; the relative
gap narrows for the 1 GiB run. The Windows 1 GiB result is also faster than its
100 MiB result, which the Windows audit flags as a likely host/affinity effect.
This is an observation, not an OS-only comparison: the runs used different
hosts, compilers, and dates, and the Windows CSVs have no run-time environment
log. See `output/windows/benchmarks/AUDIT.md` before interpreting the ratios.

## OpenSSL performance comparison

`test_crossval` proves byte equality; `bench_openssl` measures throughput with
the same AES-128-CTR primitive, payload sizes, run counts and thread count.
It is test-only and is never linked into `aestool`.

Ubuntu (GCC 15.2, 4 threads, 2026-11-05):

| Size | Pure C++ enc | OpenSSL enc | Ratio | Pure C++ dec | OpenSSL dec | Ratio |
|---|---:|---:|---:|---:|---:|---:|
| 1 MiB | 62.8 MiB/s | 2424.2 MiB/s | 38.6x | 62.4 MiB/s | 2193.4 MiB/s | 35.2x |
| 100 MiB | 46.9 MiB/s | 1251.4 MiB/s | 26.7x | 47.0 MiB/s | 1234.6 MiB/s | 26.3x |
| 1 GiB | 45.6 MiB/s | 1120.0 MiB/s | 24.6x | 46.0 MiB/s | 1105.8 MiB/s | 24.0x |

This is the expected gap: OpenSSL uses AES-NI, while the required `aes_core`
is table-based software AES. All three OpenSSL points are marked stable
(CV 8.1–8.9% at 1 MiB, 4.0–4.9% at 100 MiB/1 GiB).

Windows (MSVC 19.51, 4 threads, 2026-11-10):

| Size | Pure C++ enc | OpenSSL enc | Ratio | Pure C++ dec | OpenSSL dec | Ratio |
|---|---:|---:|---:|---:|---:|---:|
| 1 MiB | 6.580 MiB/s | 870.0 MiB/s | 132x | 6.605 MiB/s | 889.9 MiB/s | 135x |
| 100 MiB | 6.444 MiB/s | 1420.6 MiB/s | 220x | 6.455 MiB/s | 1421.1 MiB/s | 220x |
| 1 GiB | 8.644 MiB/s | 1331.6 MiB/s | 154x | 8.574 MiB/s | 1320.3 MiB/s | 154x |

The Windows OpenSSL run is partly noisy: `summary_robust.csv` marks 1 MiB
encrypt/decrypt `noisy` (58.4%/55.7% CV), 100 MiB encrypt `noisy` (28.2% CV) and
1 GiB decrypt `noisy` (26.2% CV). Use the medians (encrypt
945.6 / 1482.8 / 1401.5 MiB/s; decrypt 970.5 / 1481.7 / 1368.7 MiB/s) or treat
the ratios as order-of-magnitude, not precise. The pure C++ data are the
report's evidence of record; the Windows OpenSSL comparison is supplementary.

Regenerate on Ubuntu:

```bash
mkdir -p output/ubuntu/benchmarks/openssl
for pair in "1048576 1000" "104857600 100" "1073741824 30"; do
  set -- $pair
  ./build/ubuntu-gcc/bench_openssl --size "$1" --runs "$2" --threads 4 \
    --out "output/ubuntu/benchmarks/openssl/bench_openssl_gcc_ctr_$1.csv"
done
python3 scripts/summarize_bench.py --dir output/ubuntu/benchmarks/openssl
```

Windows (MSVC example; use `gcc`/`clang` for the other builds):

```bat
cd lab02
scripts\build_windows.bat msvc
mkdir output\windows\benchmarks\openssl 2>nul
build\windows-msvc\Release\bench_openssl.exe --size 1048576 --runs 1000 --threads 4 --out output\windows\benchmarks\openssl\bench_openssl_msvc_ctr_1048576.csv
build\windows-msvc\Release\bench_openssl.exe --size 104857600 --runs 100 --threads 4 --out output\windows\benchmarks\openssl\bench_openssl_msvc_ctr_104857600.csv
build\windows-msvc\Release\bench_openssl.exe --size 1073741824 --runs 30 --threads 4 --out output\windows\benchmarks\openssl\bench_openssl_msvc_ctr_1073741824.csv
python scripts\summarize_bench.py --dir output\windows\benchmarks\openssl
```

## AES-NI vs table-based AES (Bonus C)

Command: `--impl soft` vs `--impl ni`, single thread pinned to CPU 2, warm-up
1.0 s, runs 1000/20/3 for 1 MiB/100 MiB/1 GiB. Environment and raw CSVs:
`output/ubuntu/benchmarks/aesni/` (`environment.txt`, `1t/soft/`, `1t/ni/`).
The CPU reports the `aes` flag; the build is GCC 15.2 `-O3` and the governor
stayed `powersave` (the script could not change it without sudo).

| Size | soft enc | AES-NI enc | Speedup | soft dec | AES-NI dec | Speedup |
|---|---:|---:|---:|---:|---:|---:|
| 1 MiB | 16.779 MiB/s | 1466.603 MiB/s | 87.4x | 16.757 MiB/s | 1390.465 MiB/s | 83.0x |
| 100 MiB | 17.085 MiB/s | 1148.157 MiB/s | 67.2x | 17.437 MiB/s | 1142.911 MiB/s | 65.5x |
| 1 GiB | 15.410 MiB/s | 1195.220 MiB/s | 77.6x | 15.697 MiB/s | 1139.890 MiB/s | 72.6x |

Medians are in each `summary_robust.csv`; the 1 GiB AES-NI point is the most
stable (CV 2.0%/9.4%). The 100 MiB AES-NI point has CV 16.4%/15.0% because only
20 runs were used and the host is a laptop on `powersave`.

Single-thread numbers isolate the cipher. A 4-thread run also exists under
`4t/`, but the threaded harness copies each worker chunk before and after the
call; at AES-NI speed that copy dominates (1 GiB: 880 MiB/s at 4 threads vs
1195 MiB/s at one), so this table uses one thread. AES-192/256 stay on the
table-based path; the fast path is AES-128 only.

## Limitations

- The Ubuntu run (2026-11-05) used 4 threads, CPUs 0-3 and the `performance`
  governor, but wrote no environment log (the script is console-only). The
  1 MiB point has CV 14.4%, so cite it with that noise caveat.
- A single combined bar chart covers all three Ubuntu sizes and plots
  encrypt, decrypt and total (aggregate both directions) with 95% CI;
  `graphs/bench_ubuntu_gcc_ctr_summary.png`. The same 3-series summary is
  generated for Windows at `output/windows/benchmarks/graphs/bench_windows_msvc_ctr_summary.png`.
  `scripts/plot_compare.py` writes the own-vs-OpenSSL log-scale comparison for
  each platform (`graphs/compare_openssl_vs_own_<platform>.png`); the six older
  per-size Windows plots were removed because the summary covers the same data.
- The Windows benchmark uses the chosen 1000/100/30 counts but has no
  run-time environment log.
- Windows OpenSSL throughput now exists under
  `output/windows/benchmarks/openssl/`, but several points are flagged noisy.
  The Ubuntu comparison remains the stable one.
  OpenSSL is memory-bound here, so extra threads do not increase its throughput
  at 100 MiB/1 GiB.
- Pure C++ table-based AES is expected to be far slower than AES-NI; report
  the absolute numbers, not a claim of “fast AES”.
