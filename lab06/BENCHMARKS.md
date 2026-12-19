# Lab 6 — Post-Quantum Benchmarks

## Matrix

All numbers are measured by `pqtool bench` on one pinned CPU, with a
1-second warm-up. One row is one run; `elapsed_ms` is the average per operation
inside that run.

| Size | Runs | Ops per run | Why |
|---|---:|---:|---|
| 1 KiB | 30 | 1000 | small-message hash overhead |
| 16 KiB | 30 | 1000 | cache-resident message |
| 1 MiB | 30 | 1000 | cache boundary |
| 8 MiB | 30 | 1000 | hash cost dominates; matches the ≤ 8 MiB rule |

`pqtool` applies `--ops` to sizes ≤ 8 MiB; above 8 MiB it uses one operation
per run. All default sizes (through 8 MiB) therefore use 1000 ops. Key
generation uses 30 independent keys (one op per run).
ML-KEM keygen/encaps/decaps do not take a message, so they are recorded with
`size_bytes = 0` and 1000 ops per run. ML-DSA-44/65 and ML-KEM-512/768 are
measured by default; ML-DSA-87 and ML-KEM-1024 are available with
`ALGOS=...`.

## CSV format

```csv
algo,operation,size_bytes,run,ops,elapsed_ms,ops_per_sec
```

`summary.csv` adds mean, median, standard deviation, 95% CI and CV for both
per-operation latency and throughput. `latency_cv` is `sd / mean`.

## Run

```bash
cd lab06
scripts/build_linux.sh gcc
scripts/run_benchmarks.sh gcc
python3 scripts/plot_bench.py --dir output/ubuntu/benchmarks \
  --out-dir output/ubuntu/benchmarks/graphs --platform ubuntu-gcc
```

Environment overrides: `ALGOS`, `SIZES`, `RUNS`, `OPS`, `RUNS_KEYGEN`,
`WARMUP`, `PIN_CPU`, `OUT_DIR`.

## Results

- Ubuntu raw CSVs: `output/ubuntu/benchmarks/bench_ubuntu_gcc_*.csv` (2026-12-17, 720 rows)
- Ubuntu statistics & env: `output/ubuntu/benchmarks/summary.csv`, `bench_environment.txt`
- Ubuntu plots: `output/ubuntu/benchmarks/graphs/`
- Windows raw CSVs: `output/windows/benchmarks/bench_windows_msvc_*.csv` (2026-12-19, 720 rows; missing `bench_environment.txt` for that run — `scripts/run_benchmarks.bat` now writes it)
- Windows statistics & plots: `output/windows/benchmarks/summary.csv`, `output/windows/benchmarks/graphs/`
- Cross-OS comparison: `output/compare/cross_platform_summary.csv` and `output/compare/graph/*.png`

### Ubuntu vs Windows comparison

Regenerate with:

```bash
cd lab06
python3 scripts/plot_crossplatform.py              # mean (default)
python3 scripts/plot_crossplatform.py --stat median
```

Outputs under `output/compare/`: `cross_platform_summary.csv` (24 matched rows,
mean + median) and 9 charts under `graph/` (`cross_throughput_by_algo_1MB.png`,
`cross_latency_by_algo_16KB.png`, `cross_mlkem_and_keygen.png`,
`cross_throughput_vs_size.png`, `cross_latency_vs_size.png`,
`heatmap_throughput_ubuntu.png`, `heatmap_throughput_windows.png`,
`heatmap_throughput_ratio_windows_vs_ubuntu.png`,
`heatmap_latency_ratio_windows_vs_ubuntu.png`). Different hosts and missing
Windows env log mean ratios are indicative, not an OS-only experiment.

### ML-DSA and ML-KEM latency (Ubuntu, 2026-12-17)

| Algo | Operation | Size | Ops/run | Latency mean (ms) | 95% CI (ms) | Throughput (ops/s) | CV |
|---|---|---:|---:|---:|---:|---:|---:|
| mldsa-44 | keygen | n/a | 1 | 0.1158 | 0.0028 | 8672.2 | 6.8% |
| mldsa-44 | sign | 1 KiB | 1000 | 0.6425 | 0.0088 | 1558.7 | 3.8% |
| mldsa-44 | sign | 16 KiB | 1000 | 0.6918 | 0.0121 | 1448.8 | 4.9% |
| mldsa-44 | sign | 1 MiB | 1000 | 3.0863 | 0.0201 | 324.1 | 1.8% |
| mldsa-44 | sign | 8 MiB | 1000 | 21.4842 | 0.2854 | 46.6 | 3.7% |
| mldsa-44 | verify | 1 KiB | 1000 | 0.1262 | 0.0009 | 7927.3 | 2.1% |
| mldsa-44 | verify | 16 KiB | 1000 | 0.1733 | 0.0055 | 5804.2 | 8.9% |
| mldsa-44 | verify | 1 MiB | 1000 | 2.7172 | 0.0545 | 369.1 | 5.6% |
| mldsa-44 | verify | 8 MiB | 1000 | 20.8216 | 0.3735 | 48.1 | 5.0% |
| mldsa-65 | keygen | n/a | 1 | 0.1973 | 0.0021 | 5071.7 | 2.9% |
| mldsa-65 | sign | 1 KiB | 1000 | 1.0377 | 0.0230 | 967.0 | 6.2% |
| mldsa-65 | sign | 16 KiB | 1000 | 1.1087 | 0.0344 | 907.8 | 8.7% |
| mldsa-65 | sign | 1 MiB | 1000 | 3.7487 | 0.0562 | 267.2 | 4.2% |
| mldsa-65 | sign | 8 MiB | 1000 | 22.3900 | 0.3188 | 44.7 | 4.0% |
| mldsa-65 | verify | 1 KiB | 1000 | 0.1993 | 0.0053 | 5039.3 | 7.4% |
| mldsa-65 | verify | 16 KiB | 1000 | 0.2459 | 0.0087 | 4096.8 | 9.9% |
| mldsa-65 | verify | 1 MiB | 1000 | 2.6604 | 0.0189 | 376.0 | 2.0% |
| mldsa-65 | verify | 8 MiB | 1000 | 19.9191 | 0.0723 | 50.2 | 1.0% |
| mlkem-512 | decaps | n/a | 1000 | 0.0245 | 0.0005 | 40901.3 | 5.2% |
| mlkem-512 | encaps | n/a | 1000 | 0.0162 | 0.0003 | 61858.6 | 4.5% |
| mlkem-512 | keygen | n/a | 1 | 0.0252 | 0.0005 | 39801.0 | 5.0% |
| mlkem-768 | decaps | n/a | 1000 | 0.0323 | 0.0004 | 30971.6 | 3.3% |
| mlkem-768 | encaps | n/a | 1000 | 0.0213 | 0.0004 | 47109.4 | 5.1% |
| mlkem-768 | keygen | n/a | 1 | 0.0429 | 0.0018 | 23581.2 | 11.9% |

### Interpretation

- **Hash cost dominates at 8 MiB.** ML-DSA hashes the whole message internally,
  so sign/verify latency grows with message size even though the lattice
  arithmetic is constant. At 1 MiB and above the hash dominates; the raw
  signature size (2420/3309 bytes) is fixed.
- **Keygen is the expensive DSA operation.** One ML-DSA keygen costs many
  signatures' worth of NTT sampling and rejection checks, which is why keygen
  uses 30 repeats while sign/verify use 30 × 1000.
- **Verify is cheaper than sign.** Verification does not run rejection
  sampling or produce the signature vector.
- **ML-DSA-65 is slower than ML-DSA-44** and its signatures are 3309 bytes vs
  2420 bytes; the +5 parameter set trades size and time for NIST level 3.
- **ML-KEM is small and fast.** ML-KEM-512 encapsulation/decapsulation are
  tens of microseconds with 768-byte ciphertexts and 32-byte shared secrets.
  It is a key-establishment primitive, not a signature scheme.
- **Comparison with ECDSA/RSA-PSS (theoretical).** ECDSA P-256 signs in tens of
  microseconds with 64-byte signatures; RSA-PSS-3072 has a 384-byte signature
  and much slower keygen/sign. ML-DSA pays 2.4–4.6 KiB signatures and higher
  per-message hashing to gain post-quantum security. Lab 5 measured the
  classical primitives; the two data sets are not directly comparable because
  the hosts/dates differ.
- **Statistical caveat.** The 1 MiB/8 MiB cases are memory-bandwidth sensitive;
  95% CIs and CV are reported so the reader can judge stability. No outliers
  were trimmed.

## Bonus (+15): Formula-level ML-KEM vs OpenSSL EVP & Timing Check

Measured separately by `scripts/run_bonus.sh gcc` into `output/ubuntu/bonus/`
(2026-12-19, GCC 15.2, OpenSSL 4.0.2, `taskset -c 0`, `governor: powersave`,
`load_average: 8.05, 10.14, 8.44` from an external HashClash job — absolute
timings are elevated relative to the idle 17/12 run, so compare only same-session
ratios and interleaved valid-vs-invalid timings).

### Same-session Formula vs EVP (`30 × 1000`, keygen `30 × 1`)

| Algo | Op | EVP mean (ms) | Formula mean (ms) | Formula / EVP |
|---|---|---:|---:|---:|
| mlkem-512 | keygen | 0.0990 | 0.1654 | 1.67× |
| mlkem-512 | encaps | 0.0610 | 0.2266 | 3.72× |
| mlkem-512 | decaps | 0.0735 | 0.2678 | 3.64× |
| mlkem-768 | keygen | 0.1395 | 0.2339 | 1.68× |
| mlkem-768 | encaps | 0.0828 | 0.2516 | 3.04× |
| mlkem-768 | decaps | 0.1076 | 0.2936 | 2.73× |
| mlkem-1024 | keygen | 0.2153 | 0.3332 | 1.55× |
| mlkem-1024 | encaps | 0.1082 | 0.3979 | 3.68× |
| mlkem-1024 | decaps | 0.1652 | 0.5689 | 3.44× |

### Interleaved decaps timing (`mlkem-512`, valid vs tampered ciphertext, `30 × 1000`)

| Impl | Valid mean (ms) | Valid SD (ms) | Invalid mean (ms) | Invalid SD (ms) | Rel diff | Welch `t` |
|---|---:|---:|---:|---:|---:|---:|
| OpenSSL EVP | 0.097191 | 0.002239 | 0.097189 | 0.001888 | -0.001% | -0.003 |
| Formula | 0.265170 | 0.003312 | 0.266151 | 0.004302 | +0.370% | +0.990 |

Both implementations satisfy `|t| < 4.5` (no detectable timing difference at
this sample size under the dudect convention). Raw CSVs and logs are under
`output/ubuntu/bonus/`.
