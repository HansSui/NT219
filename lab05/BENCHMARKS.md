# Lab 5 — Benchmark method and matrix

Ubuntu results are committed under `output/ubuntu/benchmarks/`; the Windows
scripts exist but were not run here. The report prose is intentionally left for
later.

## What is measured

`sigtool bench` times `--ops` operations per sample with
`std::chrono::steady_clock` and reports the per-operation time:

| Algorithm | Operations | Message sizes |
|---|---|---|
| ECDSA-P256/SHA-256 | keygen, sign, verify | 1 KiB, 16 KiB, 1 MiB, 8 MiB |
| ECDSA-P384/SHA-384 | keygen, sign, verify | 1 KiB, 16 KiB, 1 MiB, 8 MiB |
| RSA-PSS-3072/SHA-256/salt-32 | keygen, sign, verify | 1 KiB, 16 KiB, 1 MiB, 8 MiB |

Key generation is measured separately at 30 runs of one operation. Sign and
verify use one freshly generated key per algorithm and a fixed message of each
size. All measurements use the EVP implementation (the default); the formula
path is not benchmarked because it is a correctness/bonus path, not a
production implementation.

The raw CSV schema is:

```
algo,operation,size_bytes,run,ops,elapsed_ms,ops_per_sec
```

Each row is one run containing `ops` operations; `elapsed_ms` is the average
per operation in that run. The summary computes mean, median, standard
deviation and a 95% confidence interval across runs.

## Protocol

Defaults chosen by `scripts/run_benchmarks.sh`:

- Release build (`-O3`-class CMake Release configuration).
- Single-threaded; the harness has no worker pool.
- CPU affinity `PIN_CPU=0` by default (disable with `PIN_CPU=none`).
- 1.0 s warm-up per case (`WARMUP`).
- 30 runs per case (`RUNS`), 30 keygen runs (`RUNS_KEYGEN`).
- 1000 operations per run for every benchmarked size (≤ 8 MiB; `OPS`); sizes
  above 8 MiB use 1 operation per run. Key generation uses 1 operation per run.

This matches the Lab 2/Lab 6 operation-count rule. The actual counts are
recorded in `output/ubuntu/benchmarks/bench_environment.txt` and the `ops`
column of the CSV.

The committed 2026-12-12 8 MiB rows were measured before this threshold change
(they used 1 op/run). Rerun `scripts/run_benchmarks.sh` before quoting them.

```bash
cd lab05
scripts/run_benchmarks.sh gcc
# or: RUNS=30 RUNS_KEYGEN=30 OPS=1000 WARMUP=1.0 PIN_CPU=0 scripts/run_benchmarks.sh gcc
```

Outputs:

```
output/ubuntu/benchmarks/bench_ubuntu_gcc_signatures.csv
output/ubuntu/benchmarks/summary_gcc.csv
output/ubuntu/benchmarks/bench_environment.txt
output/ubuntu/benchmarks/graph/sign_latency.png
output/ubuntu/benchmarks/graph/verify_latency.png
output/ubuntu/benchmarks/graph/keygen_latency.png
```

Windows:

```bat
scripts\run_benchmarks.bat msvc
```

## Summary and plots

`scripts/summarize_bench.py` groups by `(algo, operation, size_bytes)` and
writes one row per group with:

```
runs, ops, elapsed_{mean,median,sd,ci95}_ms, ops_{mean,median,sd,ci95}
```

`scripts/plot_bench.py` reads the raw CSV and writes:

- sign latency vs message size (log scale, 95% CI)
- verify latency vs message size (log scale, 95% CI)
- keygen latency by algorithm (log scale, 95% CI)

## What the analysis must cover

1. **Hash dominance.** For 1 KiB → 8 MiB, sign/verify latency should grow with
   message size while keygen stays flat. Separate the roughly constant
   signature-operation cost from the linear SHA-256/SHA-384 cost.
2. **Sign vs verify.** RSA-PSS signing uses the private exponent and should be
   much slower than verification with `e = 65537`; ECDSA sign and verify both
   use scalar multiplication and should be closer.
3. **ECDSA vs RSA-PSS.** Compare keygen, sign and verify latency and ops/s.
   Report the ratio, not just the raw numbers, and note run-to-run variance.
4. **Signature size.** ECDSA P-256 is 64 bytes raw or about 70–72 bytes DER;
   P-384 is 96 bytes raw or about 102–104 bytes DER; RSA-PSS-3072 is a fixed
   384-byte block. Relate size to storage and protocol overhead.
5. **Memory.** Note that the harness builds one in-memory message per size
   (8 MiB is the largest) and that RSA keys/modulus arithmetic need larger
   working buffers than P-256/P-384. No separate peak-RSS measurement is currently
   scripted; if one is required, record it with `/usr/bin/time -v` on a single
   run and state the command.
6. **Lab 6 comparison.** Use measured Lab 6 numbers if that tool exists;
   otherwise compare sizes and algorithmic structure only and label the
   comparison as theoretical.

Do not claim a result that is not in the committed CSV or log. Keep the
compiler, OpenSSL version, CPU, affinity and run counts with the evidence.
