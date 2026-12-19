# Lab 3 benchmarks

> **Status note (2026-12-19):** committed CSVs/logs were rerun on 17–18/12
> (Ubuntu 17/12, Windows 18/12) with 100 MiB = **100 × 1** (820 rows/platform).
> The environment and tables below retain the earlier 2026-12-08 Ubuntu
> (30 × 1 at 100 MiB) and 2026-12-11 Windows records; use `REPORT.md` §6 and
> the committed CSVs for current results. Optional clean rerun: see
> `docs/missing/benchmarks.md`.

## Environment (Ubuntu)

| Item | Value |
|---|---|
| CPU | 11th Gen Intel Core i5-1135G7 @ 2.40 GHz, 4 cores / 8 threads |
| RAM | host default (not constrained) |
| OS | Ubuntu 26.04 LTS, kernel 7.0.0-44-generic |
| Compiler | GCC 15.2.0, `-O3 -Wall -Wextra` |
| OpenSSL | 4.0.2 (`libcrypto.so.4`, custom prefix) |
| CMake | 4.2.3 |
| Date | 2026-12-08 |

## Method

- Build: `scripts/build_linux.sh gcc` (requires OpenSSL 4.0.x or newer; the
  committed run used 4.0.2).
- Affinity: `taskset -c 0-3` (four logical CPUs) by default.
- Threads: 4 worker threads; each worker times independent operations.
- Warm-up: 1 s per worker before each case.
- Runs: **30 runs × 1000 ops** for RSA and AES/hybrid at 1 KiB/1 MiB,
  **30 runs × 1 op** for AES/hybrid at 100 MiB. The course policy asks for
  100 runs × 1 op at 100 MiB; the committed run used 30, so the 100 MiB rows
  are indicative and should be rerun before being quoted as final.
- RSA: one operation per timed sample; message 32 bytes, OAEP-SHA256.
- AES-GCM/Hybrid: one operation per timed sample at the stated size.
- Optional bonus site: `scripts/bench_ctrhmac.sh` runs
  `rsatool bench --cases ctrhmac` with 1 thread, CPU 0 affinity, 30 × 1000 ops
  at 1 KiB/1 MiB and 30 × 1 op at 100 MiB. It covers GCM and CTR+HMAC
  encrypt/decrypt plus tag-failure timing; see the section below.
- Metrics: mean, median, sample standard deviation and 95% CI
  (`1.96 * sd / sqrt(n)`). `elapsed_ms` is per operation under four-way
  concurrency; aggregate throughput is `per-op MB/s × 4`.
- CSV: `output/ubuntu/benchmarks/bench_ubuntu_gcc_rsa_hybrid.csv`.
- Summary: `output/ubuntu/benchmarks/summary_gcc.csv`.
- Plots: `output/ubuntu/benchmarks/graph/` (grouped bars, 95% CI).
- Environment log: `output/ubuntu/benchmarks/bench_environment.txt`.

Reproduce:

```bash
cd lab03
PIN_CPU=0-3 THREADS=4 RUNS_RSA=30 RUNS_SMALL=30 RUNS_LARGE=30 \
  WARMUP=1 scripts/run_benchmarks.sh gcc
```

The script defaults are 30/30/100; the above pins all three to 30 to match the
committed run. Key generation is inherently variable (prime search); each row
is already the mean of 1000 key generations, so its SD is small. Each
platform's numbers are single-host and indicative; the two hosts are not a
controlled comparison.

Windows now has a batch wrapper, `scripts/run_benchmarks.bat`; it builds if
needed, pins CPUs 0-3, sets the High performance power plan, writes the CSV and
summary, and regenerates the plots. The committed run is from 2026-12-11:

```bat
cd lab03
set "OPENSSL_ROOT_DIR=D:\cryptolibrary"
scripts\run_benchmarks.bat msvc
```

Equivalent manual command (the committed Windows run used 30/30/30):

```bat
build\windows-msvc\Release\rsatool.exe bench --runs-rsa 30 --runs-small 30 ^
  --runs-large 30 --threads 4 --warmup 1 ^
  --out output\windows\benchmarks\bench_windows_msvc_rsa_hybrid.csv --verbose
```

Override `RUNS_RSA`, `RUNS_SMALL`, `RUNS_LARGE`, `WARMUP`, `THREADS`, `PIN_MASK`
or `OUT_DIR` as needed. Use `PIN_MASK=0` to disable affinity.

### Environment (Windows)

| Item | Value |
|---|---|
| OS | Windows 10.0.26300 (from `bench_environment.txt`) |
| Compiler | MSVC (`build\windows-msvc`) |
| OpenSSL | 4.0.x (Windows host install; no version log) |
| Threads | 4 |
| Affinity / power | Affinity mask `F`, High performance, priority high |
| Date | 2026-12-11 |

The environment log records OS, CPU, power plan, priority and affinity mask.
CSV/summary/plots are the benchmark evidence of record.

## Ubuntu vs Windows comparison

The following are median per-operation latencies from the matching GCC/MSVC
summaries. The full matched matrix contains 18 cases; Windows is higher in 15
of 18 (0.87×–4.95×). The three exceptions are 100 MiB cases where Windows is
slightly faster (0.87×–1.00×).

Regenerate the matched summary and charts with:

```bash
python3 scripts/plot_crossplatform.py
```

The script writes `output/compare/cross_platform_summary.csv` and latency /
throughput charts under `output/compare/graph/`. The summary uses median
per-operation latency and median aggregate throughput; ratios are Windows /
Ubuntu. These are measurements from different hosts, not an OS-only comparison.

| Case | Ubuntu GCC (ms) | Windows MSVC (ms) | Windows / Ubuntu |
|---|---:|---:|---:|
| RSA-3072 keygen | 222.611 | 367.320 | 1.65× |
| AES-GCM encrypt, 1 MiB | 0.268 | 1.327 | 4.95× |
| AES-GCM decrypt, 1 MiB | 0.179 | 0.730 | 4.08× |
| AES-GCM encrypt, 100 MiB | 158.745 | 159.300 | 1.00× |
| Hybrid encrypt, 1 MiB | 1.764 | 2.329 | 1.32× |
| Hybrid decrypt, 1 MiB | 1.583 | 3.442 | 2.17× |

These are measurements from different hosts, compilers, and OpenSSL builds,
not evidence that the OS alone caused the differences.

## Measured results (Ubuntu)

`elapsed` is per operation; `MB/s` is per-operation throughput; aggregate is for
all four worker threads.

| Case | Bits | Size | Threads | Runs | Ops | Mean ms | Median ms | SD ms | 95% CI ms | Mean MB/s | Aggregate MB/s |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| rsa_keygen | 3072 | — | 4 | 30 | 1000 | 219.575 | 222.611 | 13.149 | 4.705 | — | — |
| rsa_keygen | 4096 | — | 4 | 30 | 1000 | 623.975 | 633.168 | 34.924 | 12.497 | — | — |
| rsa_encrypt | 3072 | 32 B | 4 | 30 | 1000 | 0.062 | 0.061 | 0.005 | 0.002 | 0.5 | 2.1 |
| rsa_encrypt | 4096 | 32 B | 4 | 30 | 1000 | 0.092 | 0.092 | 0.003 | 0.001 | 0.3 | 1.4 |
| rsa_decrypt | 3072 | 32 B | 4 | 30 | 1000 | 1.316 | 1.320 | 0.095 | 0.034 | 0.0 | 0.1 |
| rsa_decrypt | 4096 | 32 B | 4 | 30 | 1000 | 2.632 | 2.664 | 0.193 | 0.069 | 0.0 | 0.0 |
| aes_gcm | 256 | 1 KiB | 4 | 30 | 1000 | 0.001 | 0.001 | 0.001 | 0.000 | 692.0 | 2767.9 |
| aes_gcm | 256 | 1 MiB | 4 | 30 | 1000 | 0.272 | 0.268 | 0.024 | 0.009 | 3877.6 | 15510.5 |
| aes_gcm | 256 | 100 MiB | 4 | 30 | 1 | 163.662 | 158.745 | 19.849 | 7.103 | 650.1 | 2600.4 |
| aes_gcm_decrypt | 256 | 1 KiB | 4 | 30 | 1000 | 0.002 | 0.002 | 0.000 | 0.000 | 622.8 | 2491.1 |
| aes_gcm_decrypt | 256 | 1 MiB | 4 | 30 | 1000 | 0.179 | 0.179 | 0.004 | 0.002 | 5872.0 | 23488.0 |
| aes_gcm_decrypt | 256 | 100 MiB | 4 | 30 | 1 | 90.621 | 91.535 | 8.187 | 2.930 | 1167.6 | 4670.4 |
| hybrid_encrypt | 3072 | 1 KiB | 4 | 30 | 1000 | 0.064 | 0.064 | 0.002 | 0.001 | 15.9 | 63.6 |
| hybrid_encrypt | 3072 | 1 MiB | 4 | 30 | 1000 | 1.732 | 1.764 | 0.136 | 0.049 | 610.4 | 2441.4 |
| hybrid_encrypt | 3072 | 100 MiB | 4 | 30 | 1 | 233.042 | 233.214 | 24.772 | 8.865 | 455.2 | 1820.9 |
| hybrid_decrypt | 3072 | 1 KiB | 4 | 30 | 1000 | 1.253 | 1.269 | 0.071 | 0.025 | 0.8 | 3.3 |
| hybrid_decrypt | 3072 | 1 MiB | 4 | 30 | 1000 | 1.561 | 1.583 | 0.090 | 0.032 | 674.4 | 2697.5 |
| hybrid_decrypt | 3072 | 100 MiB | 4 | 30 | 1 | 146.449 | 148.020 | 7.799 | 2.791 | 718.3 | 2873.4 |

## Measured results (Windows MSVC)

Sources: `output/windows/benchmarks/bench_windows_msvc_rsa_hybrid.csv`,
`summary_msvc.csv`, `graph/`. Same matrix as Ubuntu (30/30/30).

| Case | Bits | Size | Threads | Runs | Ops | Mean ms | Median ms | SD ms | 95% CI ms | Mean MB/s | Aggregate MB/s |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| rsa_keygen | 3072 | — | 4 | 30 | 1000 | 359.302 | 367.320 | 37.061 | 13.262 | — | — |
| rsa_keygen | 4096 | — | 4 | 30 | 1000 | 999.056 | 1026.104 | 102.333 | 36.619 | — | — |
| rsa_encrypt | 3072 | 32 B | 4 | 30 | 1000 | 0.095 | 0.097 | 0.009 | 0.003 | 0.3 | 1.4 |
| rsa_encrypt | 4096 | 32 B | 4 | 30 | 1000 | 0.155 | 0.158 | 0.012 | 0.004 | 0.2 | 0.8 |
| rsa_decrypt | 3072 | 32 B | 4 | 30 | 1000 | 2.038 | 2.088 | 0.249 | 0.089 | 0.0 | 0.1 |
| rsa_decrypt | 4096 | 32 B | 4 | 30 | 1000 | 4.205 | 4.293 | 0.400 | 0.143 | 0.0 | 0.0 |
| aes_gcm | 256 | 1 KiB | 4 | 30 | 1000 | 0.004 | 0.004 | 0.001 | 0.000 | 305.6 | 1222.3 |
| aes_gcm | 256 | 1 MiB | 4 | 30 | 1000 | 1.295 | 1.327 | 0.126 | 0.045 | 820.5 | 3282.0 |
| aes_gcm | 256 | 100 MiB | 4 | 30 | 1 | 154.731 | 159.300 | 20.902 | 7.480 | 698.9 | 2795.4 |
| aes_gcm_decrypt | 256 | 1 KiB | 4 | 30 | 1000 | 0.003 | 0.003 | 0.000 | 0.000 | 358.3 | 1433.1 |
| aes_gcm_decrypt | 256 | 1 MiB | 4 | 30 | 1000 | 0.714 | 0.730 | 0.065 | 0.023 | 1486.7 | 5946.8 |
| aes_gcm_decrypt | 256 | 100 MiB | 4 | 30 | 1 | 89.538 | 88.225 | 14.124 | 5.054 | 1212.8 | 4851.2 |
| hybrid_encrypt | 3072 | 1 KiB | 4 | 30 | 1000 | 0.129 | 0.129 | 0.003 | 0.001 | 8.0 | 31.8 |
| hybrid_encrypt | 3072 | 1 MiB | 4 | 30 | 1000 | 2.226 | 2.329 | 0.256 | 0.092 | 480.1 | 1920.3 |
| hybrid_encrypt | 3072 | 100 MiB | 4 | 30 | 1 | 201.759 | 203.726 | 18.486 | 6.615 | 525.4 | 2101.8 |
| hybrid_decrypt | 3072 | 1 KiB | 4 | 30 | 1000 | 2.150 | 2.220 | 0.261 | 0.093 | 0.5 | 2.0 |
| hybrid_decrypt | 3072 | 1 MiB | 4 | 30 | 1000 | 3.352 | 3.442 | 0.348 | 0.124 | 317.9 | 1271.6 |
| hybrid_decrypt | 3072 | 100 MiB | 4 | 30 | 1 | 139.671 | 144.782 | 19.217 | 6.877 | 772.0 | 3087.9 |

## Bonus: GCM vs CTR+HMAC (Ubuntu, 1 thread)

Source: `output/ubuntu/benchmarks/summary_ctrhmac_gcc.csv`; environment in
`bench_ctrhmac_environment.txt`. Reproduce with `scripts/bench_ctrhmac.sh gcc`.
This suite is separate from the 4-thread matrix above and is not comparable to
it row by row.

| Case | Size | Runs | Ops/run | Mean ms | 95% CI ms | Mean MB/s | 95% CI MB/s |
|---|---:|---:|---:|---:|---:|---:|---:|
| aes_gcm | 1 KiB | 30 | 1000 | 0.001 | 0.000 | 1427.1 | 14.1 |
| aes_gcm | 1 MiB | 30 | 1000 | 0.147 | 0.001 | 7153.5 | 25.5 |
| aes_gcm | 100 MiB | 30 | 1 | 82.349 | 0.440 | 1273.6 | 6.6 |
| aes_gcm_decrypt | 1 KiB | 30 | 1000 | 0.001 | 0.000 | 1577.6 | 15.5 |
| aes_gcm_decrypt | 1 MiB | 30 | 1000 | 0.105 | 0.001 | 10000.4 | 59.5 |
| aes_gcm_decrypt | 100 MiB | 30 | 1 | 47.459 | 0.269 | 2209.9 | 12.1 |
| aes_ctr_hmac_encrypt | 1 KiB | 30 | 1000 | 0.002 | 0.000 | 492.4 | 6.5 |
| aes_ctr_hmac_encrypt | 1 MiB | 30 | 1000 | 0.805 | 0.002 | 1302.0 | 2.6 |
| aes_ctr_hmac_encrypt | 100 MiB | 30 | 1 | 148.126 | 0.998 | 708.1 | 4.5 |
| aes_ctr_hmac_decrypt | 1 KiB | 30 | 1000 | 0.002 | 0.000 | 485.7 | 5.6 |
| aes_ctr_hmac_decrypt | 1 MiB | 30 | 1000 | 0.792 | 0.001 | 1324.7 | 2.4 |
| aes_ctr_hmac_decrypt | 100 MiB | 30 | 1 | 147.215 | 0.601 | 712.4 | 2.9 |

GCM / CTR+HMAC ratios are 2.90× (encrypt) and 3.25× (decrypt) at 1 KiB,
5.49× and 7.55× at 1 MiB, and 1.80× and 3.10× at 100 MiB.

Authentication-failure timing, 1 MiB payload, one tag bit flipped:

| Case | Mean ms | 95% CI ms |
|---|---:|---:|
| aes_gcm_decrypt_valid | 0.106 | 0.001 |
| aes_gcm_decrypt_bad_tag_first | 0.123 | 0.001 |
| aes_gcm_decrypt_bad_tag_mid | 0.125 | 0.001 |
| aes_gcm_decrypt_bad_tag_last | 0.125 | 0.001 |
| aes_ctr_hmac_decrypt_valid | 0.798 | 0.003 |
| aes_ctr_hmac_decrypt_bad_tag_first | 0.665 | 0.003 |
| aes_ctr_hmac_decrypt_bad_tag_mid | 0.662 | 0.003 |
| aes_ctr_hmac_decrypt_bad_tag_last | 0.662 | 0.002 |

The spread across tag positions is 0.002 ms for GCM and 0.003 ms for
CTR+HMAC, within or near the 95% CI. The valid-vs-invalid gap is an
operation-level effect (CTR+HMAC skips CTR after a failed MAC; GCM's library
path returns no plaintext), not a per-byte leak: it reveals only tag validity,
which the API already reports.

## Interpretation

- **RSA decryption is much slower than encryption** at the same key size
  (1.316 ms vs 0.062 ms at 3072 under four-way concurrency, 21.2×). Encryption
  uses the public exponent; private operations use the secret exponent/CRT and
  are dominated by modular exponentiation.
- **4096-bit RSA is roughly 1.5–2.8× slower** than 3072 in this run (keygen
  2.84×, encrypt 1.48×, decrypt 2.00×). The larger modulus also raises the
  direct plaintext limit from 318 to 446 bytes, but the safety margin and
  performance cost favor 3072 unless a longer lifetime is required.
- **AES-GCM throughput is in the GB/s range** because AES-NI and GCM run in
  hardware; four threads reach about 15.5 GB/s aggregate for 1 MiB encryption
  and 23.5 GB/s for 1 MiB decryption on this host. RSA processes one small block
  per operation. This is why bulk data uses a symmetric cipher.
- **Hybrid overhead is dominated by RSA at small sizes** (1 KiB: 0.064 ms
  encrypt, 1.253 ms decrypt) and by AES-GCM at large sizes (100 MiB: 233 ms
  encrypt, 146 ms decrypt per op under four-way concurrency). The crossover is
  expected: one RSA wrap/unwrap plus a fast symmetric pass.
- **Four-way concurrency increases per-op latency for large payloads** because
  the workers share memory bandwidth; aggregate throughput still rises. The
  100 MiB rows have CV 9–16% because only 30 runs were taken (policy asks 100);
  treat them as indicative.
- **Memory/CPU:** the tool holds the plaintext and ciphertext in memory, so peak
  memory is several times the payload (100 MiB case; four concurrent operations
  increase it further); a streaming envelope would reduce this. RSA key
  generation is the only CPU-expensive setup step.
- **Windows MSVC vs Ubuntu GCC:** the same ordering holds (RSA private >
  public, hybrid dominated by RSA at small sizes and AES at large sizes), but
  absolute numbers differ. At 1 MiB, AES-GCM encrypt is 820.5 MB/s on Windows
  and 3877.6 MB/s on Ubuntu; RSA-3072 keygen is 359.3 ms vs 219.6 ms. At
  100 MiB three cases are within 0.87×–1.00× (Windows slightly faster). Different
  OS, compiler and OpenSSL build mean these are observations, not a controlled
  cross-platform comparison.
