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

- Raw CSVs: `output/ubuntu/benchmarks/bench_ubuntu_gcc_*.csv`
- Statistics: `output/ubuntu/benchmarks/summary.csv`
- Environment: `output/ubuntu/benchmarks/bench_environment.txt`
- Plots: `output/ubuntu/benchmarks/graphs/`
- Windows: scripted only; no Windows evidence is claimed here.

### ML-DSA latency

The 8 MiB rows below were measured under the old 1-op policy; rerun before
quoting them.

| Algo | Operation | Size | Ops/run | Latency mean (ms) | 95% CI (ms) | Throughput (ops/s) | CV |
|---|---|---:|---:|---:|---:|---:|---:|
| mldsa-44 | keygen | n/a | 1 | 0.1048 | 0.000744 | 9548.3 | 2.0% |
| mldsa-44 | sign | 1 KiB | 1000 | 0.6263 | 0.00608 | 1597.7 | 2.7% |
| mldsa-44 | sign | 16 KiB | 1000 | 0.6646 | 0.00783 | 1506.2 | 3.3% |
| mldsa-44 | sign | 1 MiB | 1000 | 2.998 | 0.00928 | 333.6 | 0.9% |
| mldsa-44 | sign | 8 MiB | 1 | 20.01 | 0.223 | 50.0 | 3.1% |
| mldsa-44 | verify | 1 KiB | 1000 | 0.1237 | 0.000657 | 8084.8 | 1.5% |
| mldsa-44 | verify | 16 KiB | 1000 | 0.1581 | 0.00145 | 6327.1 | 2.6% |
| mldsa-44 | verify | 1 MiB | 1000 | 2.515 | 0.0167 | 397.8 | 1.8% |
| mldsa-44 | verify | 8 MiB | 1 | 19.28 | 0.227 | 51.9 | 3.3% |
| mldsa-65 | keygen | n/a | 1 | 0.1816 | 0.00327 | 5519.0 | 5.0% |
| mldsa-65 | sign | 1 KiB | 1000 | 1.017 | 0.00865 | 983.9 | 2.4% |
| mldsa-65 | sign | 16 KiB | 1000 | 1.045 | 0.0113 | 958.0 | 3.0% |
| mldsa-65 | sign | 1 MiB | 1000 | 3.498 | 0.0474 | 286.3 | 3.8% |
| mldsa-65 | sign | 8 MiB | 1 | 19.59 | 0.362 | 51.2 | 5.2% |
| mldsa-65 | verify | 1 KiB | 1000 | 0.1902 | 0.00134 | 5259.5 | 2.0% |
| mldsa-65 | verify | 16 KiB | 1000 | 0.2285 | 0.00171 | 4378.9 | 2.1% |
| mldsa-65 | verify | 1 MiB | 1000 | 2.69 | 0.0328 | 372.1 | 3.4% |
| mldsa-65 | verify | 8 MiB | 1 | 21.27 | 0.53 | 47.2 | 7.0% |
| mlkem-512 | decaps | n/a | 1000 | 0.02379 | 0.000476 | 42152.4 | 5.6% |
| mlkem-512 | encaps | n/a | 1000 | 0.01609 | 0.000233 | 62240.6 | 4.0% |
| mlkem-512 | keygen | n/a | 1 | 0.02229 | 0.000215 | 44887.2 | 2.7% |
| mlkem-768 | decaps | n/a | 1000 | 0.03071 | 0.000277 | 32577.2 | 2.5% |
| mlkem-768 | encaps | n/a | 1000 | 0.02006 | 0.000305 | 49938.9 | 4.2% |
| mlkem-768 | keygen | n/a | 1 | 0.0335 | 0.000561 | 29913.1 | 4.7% |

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
