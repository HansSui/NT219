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
- **Output:** one CSV per size plus `bench_environment.txt`; progress is
  console-only.
- **Progress:** `--verbose` prints `progress:` lines to stderr with run count,
  percentage, elapsed time and ETA, then a final `bench: completed ...` line.
  Both benchmark scripts pass `--verbose` automatically; progress is not added
  to the CSV.

### Actual committed data vs documented matrix

Ubuntu CSVs were measured on 2026-12-09 with GCC 15.2; Windows CSVs were
measured on 2026-12-09 with MSVC 19.51:

| Platform | Size | Committed rows | Blueprint nominal | Notes |
|---|---|---:|---:|---|
| Ubuntu GCC 15.2 (2026-12-09) | 1 MiB | 30 | 1000 | 4 threads, CPUs 0-3, `performance`; CV 16.2% |
| Ubuntu GCC 15.2 (2026-12-09) | 100 MiB | 100 | 500 | 4 threads, CPUs 0-3; CV 9.6% |
| Ubuntu GCC 15.2 (2026-12-09) | 1 GiB | 30 | 50 | 4 threads, CPUs 0-3; CV 8.4% |
| Windows MSVC 19.51 (2026-12-09) | 1 MiB | 30 | 1000 | 4 threads; CV 6.0% |
| Windows MSVC 19.51 (2026-12-09) | 100 MiB | 100 | 500 | 4 threads; CV 2.3% |
| Windows MSVC 19.51 (2026-12-09) | 1 GiB | 30 | 50 | 4 threads; CV 0.6% |

The recorded Ubuntu matrix is 30/100/30 (30 runs × 1000 ops at 1 MiB, then
100 and 30 runs × 1 op). All three are at or above the course's “N >= 30”
band, so the data is usable for observation; the blueprint's 1000/500/50 is a
nominal target, not the chosen run. The Windows run uses 30/100/30.
Ubuntu uses the current warm-up/thread/pinning protocol. Windows has
`bench_environment.txt` with affinity `F`, priority high and 4 threads, but its
OS/CPU/power-plan fields are unresolved placeholders. See
`output/windows/benchmarks/AUDIT.md`.

Committed Windows means: **9.761 / 9.965 / 9.965 MiB/s** encrypt and
**9.829 / 9.957 / 9.945 MiB/s** decrypt for 1 MiB / 100 MiB / 1 GiB. CVs are
6.0% / 2.3% / 0.6% encrypt and 1.6% / 1.8% / 1.1% decrypt;
`summary_robust.csv` marks all three `ok` with zero outliers. Throughput is
nearly flat across sizes in this run.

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
| 1 MiB | 43.135 / 43.120 | 9.865 / 9.870 | 0.229 / 0.229 |
| 100 MiB | 45.230 / 47.300 | 9.980 / 9.980 | 0.221 / 0.211 |
| 1 GiB | 50.720 / 50.065 | 9.970 / 9.965 | 0.197 / 0.199 |

In these recorded runs, Windows throughput is about 4.4–5.1× lower at every
size. This is an observation, not an OS-only comparison: the runs used different
hosts, compilers, and dates; the Windows environment log has unresolved
OS/CPU/power-plan fields. See `output/windows/benchmarks/AUDIT.md` before
interpreting the ratios.

## OpenSSL performance comparison

`test_crossval` proves byte equality; `bench_openssl` measures throughput with
the same AES-128-CTR primitive, payload sizes, run counts and thread count.
It is test-only and is never linked into `aestool`.

Ubuntu OpenSSL run (GCC 15.2, 4 threads, 2026-12-12; pure C++ medians from
2026-12-09):

| Size | Pure C++ enc (median) | OpenSSL enc (median) | Ratio | Pure C++ dec (median) | OpenSSL dec (median) | Ratio |
|---|---:|---:|---:|---:|---:|---:|
| 1 MiB | 43.1 MiB/s | 5219.5 MiB/s | 121.0x | 43.1 MiB/s | 5242.0 MiB/s | 121.6x |
| 100 MiB | 45.2 MiB/s | 1347.7 MiB/s | 29.8x | 47.3 MiB/s | 1333.1 MiB/s | 28.2x |
| 1 GiB | 50.7 MiB/s | 1179.9 MiB/s | 23.3x | 50.1 MiB/s | 1176.4 MiB/s | 23.5x |

This is the expected gap: OpenSSL uses AES-NI, while the required `aes_core`
is table-based software AES. All three OpenSSL points are marked `ok`
(CV 10.5–12.6% at 1 MiB, 5.5–7.2% at 100 MiB, 3.3–3.4% at 1 GiB). The 1 MiB
figure is steady-state (30 runs × 1000 ops); the earlier ~2424 MiB/s came from
1000 runs × 1 op and is not comparable.

Windows (MSVC 19.51, 4 threads; C++ 2026-12-09, OpenSSL 2026-11-10):

| Size | Pure C++ enc | OpenSSL enc | Ratio | Pure C++ dec | OpenSSL dec | Ratio |
|---|---:|---:|---:|---:|---:|---:|
| 1 MiB | 9.761 MiB/s | 870.0 MiB/s | 89x | 9.829 MiB/s | 889.9 MiB/s | 91x |
| 100 MiB | 9.965 MiB/s | 1420.6 MiB/s | 143x | 9.957 MiB/s | 1421.1 MiB/s | 143x |
| 1 GiB | 9.965 MiB/s | 1331.6 MiB/s | 134x | 9.945 MiB/s | 1320.3 MiB/s | 133x |

The Windows OpenSSL run is partly noisy: `summary_robust.csv` marks 1 MiB
encrypt/decrypt `noisy` (58.4%/55.7% CV), 100 MiB encrypt `noisy` (28.2% CV) and
1 GiB decrypt `noisy` (26.2% CV). Use the medians (encrypt
945.6 / 1482.8 / 1401.5 MiB/s; decrypt 970.5 / 1481.7 / 1368.7 MiB/s), giving
about 96–149x, or treat the ratios as order-of-magnitude, not precise. The pure C++ data are the
report's evidence of record; the Windows OpenSSL comparison is supplementary.

> **Evidence note:** the committed Windows OpenSSL CSVs were produced before
> `bench_openssl` gained `--ops`: the 1 MiB file is 1000 runs × 1 op, not the
> current 30 × 1000 matrix. Rebuild on Windows and rerun the commands below
> before quoting the Windows ratio; the Ubuntu CSV was regenerated with the
> current matrix and `ops` column.

Regenerate on Ubuntu:

```bash
mkdir -p output/ubuntu/benchmarks/openssl
for triple in "1048576 30 1000" "104857600 100 1" "1073741824 30 1"; do
  set -- $triple
  ./build/ubuntu-gcc/bench_openssl --size "$1" --runs "$2" --ops "$3" --threads 4 \
    --out "output/ubuntu/benchmarks/openssl/bench_openssl_gcc_ctr_$1.csv"
done
python3 scripts/summarize_bench.py --dir output/ubuntu/benchmarks/openssl
```

Windows (MSVC example; use `gcc`/`clang` for the other builds):

```bat
cd lab02
scripts\build_windows.bat msvc
mkdir output\windows\benchmarks\openssl 2>nul
build\windows-msvc\Release\bench_openssl.exe --size 1048576 --runs 30 --ops 1000 --threads 4 --out output\windows\benchmarks\openssl\bench_openssl_msvc_ctr_1048576.csv
build\windows-msvc\Release\bench_openssl.exe --size 104857600 --runs 100 --ops 1 --threads 4 --out output\windows\benchmarks\openssl\bench_openssl_msvc_ctr_104857600.csv
build\windows-msvc\Release\bench_openssl.exe --size 1073741824 --runs 30 --ops 1 --threads 4 --out output\windows\benchmarks\openssl\bench_openssl_msvc_ctr_1073741824.csv
python scripts\summarize_bench.py --dir output\windows\benchmarks\openssl
```

## AES-NI vs table-based AES (Bonus C)

> **Evidence note:** the committed `output/ubuntu/benchmarks/aesni/` CSVs were
> recorded with the older `1000/20/3` (`1000 runs x 1 op` at 1 MiB) matrix.
> Both `scripts/run_benchmarks.sh` and `scripts/run_benchmarks.bat` already
> default to the current `30 x 1000 ops` matrix for 1 MiB (<= 1 MiB), `100 x 1`
> for 100 MiB, and `30 x 1` for 1 GiB, and pin to CPU 2 when `THREADS=1`.

Regenerate `soft` vs `ni` (1 thread) on Ubuntu:

```bash
cd lab02
THREADS=1 IMPL=soft OUT_DIR=output/ubuntu/benchmarks/aesni/1t/soft scripts/run_benchmarks.sh gcc
THREADS=1 IMPL=ni   OUT_DIR=output/ubuntu/benchmarks/aesni/1t/ni   scripts/run_benchmarks.sh gcc
```

Windows (MSVC example):

```bat
cd lab02
set THREADS=1
set IMPL=soft
set OUT_DIR=output\windows\benchmarks\aesni\1t\soft
scripts\run_benchmarks.bat msvc
set IMPL=ni
set OUT_DIR=output\windows\benchmarks\aesni\1t\ni
scripts\run_benchmarks.bat msvc
```

Committed run details (`output/ubuntu/benchmarks/aesni/`): `--impl soft` vs
`--impl ni`, single thread pinned to CPU 2, warm-up 1.0 s, runs 1000/20/3 for
1 MiB/100 MiB/1 GiB. The CPU reports the `aes` flag; the build is GCC 15.2 `-O3`
and the governor stayed `powersave` (the script could not change it without sudo).

| Size | soft enc | AES-NI enc | Speedup | soft dec | AES-NI dec | Speedup |
|---|---:|---:|---:|---:|---:|---:|
| 1 MiB | 18.820 MiB/s | 2191.440 MiB/s | 116.4x | 18.830 MiB/s | 2211.670 MiB/s | 117.5x |
| 100 MiB | 18.570 MiB/s | 1300.995 MiB/s | 70.1x | 18.680 MiB/s | 1252.690 MiB/s | 67.1x |
| 1 GiB | 18.710 MiB/s | 1296.995 MiB/s | 69.3x | 18.710 MiB/s | 1252.810 MiB/s | 67.0x |

Values are medians from each `summary_robust.csv`; all three points are `ok`
(CV 0.04-1.0%, 0% outliers).

Single-thread numbers isolate the cipher. A 4-thread run also exists under
`4t/`, but the threaded harness copies each worker chunk before and after the
call; at AES-NI speed that copy dominates (1 GiB: 891 MiB/s at 4 threads vs
1297 MiB/s at one), so this table uses one thread. AES-192/256 stay on the
table-based path; the fast path is AES-128 only.

## Limitations

- The Ubuntu run (2026-12-09) used 4 threads, CPUs 0-3 and the `performance`
  governor; `bench_environment.txt` records the protocol. The 1 MiB point has
  CV 16.2% / 22.5% (enc/dec), so cite it with that noise caveat.
- A single combined bar chart covers all three Ubuntu sizes and plots
  encrypt, decrypt and total (aggregate both directions) with 95% CI;
  `graphs/bench_ubuntu_gcc_ctr_summary.png`. The same 3-series summary is
  generated for Windows at `output/windows/benchmarks/graphs/bench_windows_msvc_ctr_summary.png`.
  `scripts/plot_compare.py` writes the own-vs-OpenSSL log-scale comparison for
  each platform (`graphs/compare_openssl_vs_own_<platform>.png`); the six older
  per-size Windows plots were removed because the summary covers the same data.
- The Windows benchmark uses the chosen 30/100/30 counts; its environment log
  has affinity/priority/threads but unresolved OS/CPU/power-plan fields.
- Windows OpenSSL throughput now exists under
  `output/windows/benchmarks/openssl/`, but several points are flagged noisy.
  The Ubuntu comparison remains the stable one.
  OpenSSL is memory-bound here, so extra threads do not increase its throughput
  at 100 MiB/1 GiB.
- Pure C++ table-based AES is expected to be far slower than AES-NI; report
  the absolute numbers, not a claim of “fast AES”.
