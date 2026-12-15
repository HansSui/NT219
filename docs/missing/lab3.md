# Lab 3 - Missing / Lacking

**Audit date:** 2026-11-10
**Sources:** `docs/Lab3.txt`, `docs/lab requirement.md`,
`docs/GradingSystem.txt`, `docs/blueprint/labs/lab3.md`, `lab03/`
**Method:** rebuilt Lab 3 on Ubuntu 26.04 with GCC 15.2 and OpenSSL 4.0.2,
ran `--kat`, all CTest targets and the report tables against the committed
benchmark CSV; reviewed the CLI, negative tests, build scripts and plot
pipeline; regenerated the three plots as grouped bars. Windows evidence is
taken from the committed MSVC 2026-11-10 and MinGW GCC 2026-11-09 logs; MinGW
Clang was not rerun here.

Status legend: **OK** = present and verified, **Partial** = present but
incomplete, **Missing** = not present, **Not verified** = no evidence here.

## Verdict

The Lab 3 implementation meets the functional brief: RSA-3072/4096 OAEP with
SHA-256 and an optional label, PEM/DER/metadata key output, automatic
AES-256-GCM hybrid envelope, fail-closed negative tests, and a complete
benchmark matrix. The 2026-12-13 update is **99/100 core** plus **15/15
optional bonus** (manual OAEP +5, hybrid analysis 10/10 with the CTR+HMAC
throughput and tag-failure timing study). The unscored gaps are submission work
(PDF/archive) and Windows' missing `bench_ctrhmac` test, not a broken RSA or
envelope path.

Two real documentation defects were fixed in this pass: the report/benchmark
tables had been written before the final benchmark rerun and disagreed with
`summary_gcc.csv`, and the line-chart plots hid the RSA encrypt/decrypt and
hybrid-vs-AES comparison.

## Verified state after fixes

| Check | Ubuntu | Windows |
|---|---|---|
| Build and `ctest` | Pass, 6/6 (GCC 15.2; committed Clang log 5/5 predates the new smoke test) | Pass, 5/5 (MSVC 2026-12-10; MinGW GCC and Clang 2026-12-09) |
| CLI KAT | `2 passed, 0 failed` (GCC and Clang logs) | `2 passed, 0 failed` (MSVC + MinGW GCC + MinGW Clang) |
| Unit/negative tests | OAEP 36/9; hybrid 36/6; negative 20/5 (current GCC run; committed ctest log has no counts) | MSVC and MinGW GCC/Clang: OAEP 36/9; hybrid 36/6; negative 20/5 |
| CLI negative suite | Pass (label, wrong key, tampered payload/header, malformed input) | Pass (`cli_test.cmake`) |
| Benchmark data | 18-case CSV, summary, 3 plots (30 × 1000 ops; 100 MiB 30 × 1; 4 threads) | 18-case CSV, summary, 3 plots |
| Docs vs evidence | Tables now match `summary_gcc.csv` | N/A |

Ubuntu commands used:

```bash
cd lab03
scripts/build_linux.sh gcc
./build/ubuntu-gcc/rsatool --kat kat/oaep_vectors.json
(cd build/ubuntu-gcc && ctest --output-on-failure)
```

## Gaps

| ID | Gap | Requirement | Ubuntu | Windows | Severity |
|---|---|---|---|---|---|
| L3-01 | No Windows build/test/KAT evidence | C-13; rubric cross-platform 5 | N/A | Fixed 2026-11-10 (MSVC + MinGW GCC) | Closed |
| L3-02 | Final report PDF/DOCX and archive absent (identity filled) | C-13, C-14; report 10 | Partial | Partial | High (submission) |
| L3-03 | No Windows benchmark run or benchmark script | Performance evidence | N/A | Fixed 2026-11-10 (script + data) | Closed |
| L3-04 | Report/BENCHMARKS tables disagreed with the committed CSV | Report quality | Fixed 2026-11-09 | N/A | Closed |
| L3-05 | Line plots obscured the required comparisons | Performance plots | Fixed 2026-11-09 | N/A | Closed |
| L3-06 | Manual OAEP padding bonus not implemented | Bonus +5 | Fixed 2026-11-10 | Fixed 2026-11-10 | Closed |
| L3-07 | Hybrid security analysis is partial | Bonus +10 | Fixed 2026-12-13 (10/10) | N/A | Closed |

### L3-01 - Windows build, tests and KAT (fixed 2026-11-10)

`scripts/build_windows.bat` supports MSVC, MinGW GCC and MinGW Clang and requires
OpenSSL 4.0.x or newer. It now saves the CTest log and a KAT log under
`lab03/output/windows/test_results/` after every run.

Committed Windows evidence:

- `ctest_msvc.txt`: 5/5 passed (MSVC 19.51, 2026-12-10), OAEP 36/9, hybrid
  36/6, negative 20/5, KAT 2/2, CLI all passed.
- `kat_msvc.txt`: `2 passed, 0 failed`.
- `ctest_mingw_gcc.txt`/`ctest_mingw_clang.txt` and their KAT logs: 5/5 and
  2/2 (2026-12-09), with the same 36/9, 36/6 and 20/5 assertion counts.
- None of the Windows toolchains runs the sixth test, `bench_ctrhmac`; that
  smoke suite is Linux-only.

Reproduce on a Windows host:

```bat
cd lab03
set "OPENSSL_ROOT_DIR=D:\cryptolibrary"
scripts\build_windows.bat msvc
```

### L3-02 - Final report package is not produced

`REPORT.md`, `README.md` and `BENCHMARKS.md` contain the objectives, design,
security discussion, test evidence, performance analysis and self-grade. The
student identity is filled (Nguyễn Công Tuấn / 25522012 / NT219.R11.ANTT), but:

- No PDF/DOCX export exists.
- No submission archive exists.

This is the only core deduction: report quality 9/10. The rubric content itself
is present; Windows evidence is no longer a deduction.

### L3-03 - Windows benchmark data (fixed 2026-11-10)

**Fixed 2026-11-10.** `scripts/run_benchmarks.bat` now mirrors the Linux
wrapper (build-if-needed, CPU affinity, High performance plan, CSV, summary and
plots). Windows MSVC data is committed under `output/windows/benchmarks/`:
`bench_windows_msvc_rsa_hybrid.csv`, `summary_msvc.csv` and three grouped plots.
The benchmark is not required on both OSes by the brief, but the Windows run now
strengthens the performance evidence. Reproduce with
`scripts\run_benchmarks.bat msvc`.

### L3-04 - Documentation tables were stale (fixed 2026-11-11)

`BENCHMARKS.md` and `REPORT.md` were written at 14:02 on 2026-11-07, then the
benchmark was rerun. The 2026-11-09 pass reconciled them to the then-current
summary (RSA-3072 keygen 186.41 ms, AES-GCM 1 MiB encryption 3756.7 MB/s), but a
later Ubuntu rerun and the Windows rerun changed both committed summaries again
and left the tables stale. The tables, ratio statements and GB/s figures are now
reconciled with `summary_gcc.csv` (RSA-3072 keygen 180.16 ms, AES-GCM 1 MiB
3021.5 MB/s) and `summary_msvc.csv` (369.27 ms, 691.5 MB/s). The CSV/summary are
the evidence of record; do not hand-edit them.

### L3-05 - Line-chart plots hid the comparisons (fixed)

The old `plot_bench.py` drew lines between 3072 and 4096 bits. RSA keygen
(~180/606 ms) swamped encrypt (0.05/0.10 ms) and decrypt (1.22/2.66 ms) on a
linear scale, and the AES/hybrid throughput lines connected discrete payload
sizes. The script now draws grouped bars with 95% CI whiskers and value labels,
matching the Lab 1/Lab 2 comparison style:

- `rsa_latency.png`: 3072 vs 4096, grouped keygen/encrypt/decrypt, log scale.
- `hybrid_throughput.png`: 1 KiB/1 MiB/100 MiB, grouped AES-GCM and hybrid
  encrypt/decrypt, aggregate MB/s.
- `hybrid_latency.png`: same groups, per-operation ms on a log scale.

Regenerate with:

```bash
cd lab03
python3 scripts/plot_bench.py \
  --input output/ubuntu/benchmarks/bench_ubuntu_gcc_rsa_hybrid.csv \
  --out-dir output/ubuntu/benchmarks/graph --platform ubuntu-gcc
```

### L3-06 - Manual OAEP bonus (fixed 2026-11-10)

`src/rsa.cpp` now implements OAEP encoding/decoding with MGF1-SHA-256, XOR
masking and a best-effort constant-time padding check, while the EVP path
remains available. `tests/test_oaep.cpp` and `tests/test_hybrid.cpp` cover the
manual path. It passes on Ubuntu and MSVC, so the +5 bonus is claimed; the
MinGW GCC log predates these test additions.

### L3-07 - Hybrid security analysis bonus (fixed 2026-12-13)

`REPORT.md` compares the envelope with direct RSA, explains the TLS hybrid
design and the forward-secrecy limitation, and proposes ECDHE/ML-KEM. The
optional AES-256-CTR + HMAC-SHA256 comparison is implemented in
`src/hybrid.cpp`, unit-tested (round-trip, wrong AAD/tag/IV, tampered
ciphertext, empty payload), and now benchmarked with
`rsatool bench --cases ctrhmac` / `scripts/bench_ctrhmac.sh` (1 thread,
30 × 1000 ops at 1 KiB/1 MiB, 30 × 1 op at 100 MiB). GCM is 5.5×/7.5× faster
than CTR+HMAC at 1 MiB; the tag-failure study flips one bit at the first,
middle and last tag byte and shows no position dependence (spread ≤ 0.003 ms,
within the 95% CI). The data is in
`output/ubuntu/benchmarks/summary_ctrhmac_gcc.csv`, discussed in `REPORT.md`
§6.11 and `BENCHMARKS.md`. The +10 bonus is claimed at 10/10.

## Rubric regrade 2026-11-10

Rubric from `docs/Lab3.txt`: 100 core + 15 bonus.

| Criterion | Max | Score | Reason |
|---|---:|---:|---|
| Correct RSA-OAEP (SHA-256) | 20 | 20 | 3072/4096, MGF1-SHA-256, optional label, limit test, KAT 2/2 |
| Correct hybrid envelope | 20 | 20 | Auto-switch, AES-256-GCM, 96-bit IV, RSA-wrapped key, authenticated decrypt |
| Key management and formats | 15 | 15 | PEM + DER + metadata; <3072 rejected; 3072/4096 tested |
| Negative tests and secure errors | 15 | 15 | Altered ciphertext/tag/IV/wrapped key/header, wrong key/label, malformed input; no output on failure |
| Performance study and analysis | 15 | 15 | Full matrix, CI, grouped plots and interpretation on Ubuntu and Windows MSVC |
| Cross-platform build and documentation | 5 | 5 | Ubuntu GCC/Clang and Windows MSVC/MinGW GCC/MinGW Clang verified |
| Report quality | 10 | 9 | Content complete; PDF/archive missing |
| **Core** | **100** | **99** | |
| Bonus: manual OAEP | +5 | +5 | MGF1/XOR/manual decode, interop, limit and fail-closed tests |
| Bonus: hybrid security analysis | +10 | 10 | TLS/envelope/forward secrecy plus CTR+HMAC benchmark and tag-failure timing |
| **Total** | **115** | **114** | |

The safe claim is **99/100 core + 15 bonus = 114** until the PDF/archive
exists.

## Per-environment actions

### Ubuntu

1. Re-run `scripts/build_linux.sh gcc`, `--kat` and `ctest`; all pass
   2026-12-13 (`ctest` 6/6 after adding the bonus smoke test).
2. Keep the committed benchmark CSV/summary; regenerate plots with
   `scripts/plot_bench.py` after any rerun.
3. Optionally regenerate `output/ubuntu/test_results/` logs if the submission
   needs fresh console evidence.

### Windows

1. ~~Build with OpenSSL 4.0.x and run KAT + `ctest` (see L3-01).~~ Done for
   MSVC 2026-12-10 and MinGW GCC/Clang 2026-12-09.
2. ~~Run the benchmark and commit CSV/summary/plots under `output/windows/`.~~
   Done 2026-11-10; reproduce with `scripts\run_benchmarks.bat msvc`.
3. Windows benchmark is now in `BENCHMARKS.md`; keep it labelled Windows MSVC.

### Submission

1. ~~Fill student identity in `REPORT.md`.~~ Done 2026-11-10.
2. Export PDF/DOCX and create the archive.
3. Keep the OpenSSL 4.0.x requirement and Windows evidence statement accurate.

## Benchmark commands

Linux (already run; this is the reproducible command):

```bash
cd lab03
PIN_CPU=0-3 THREADS=4 RUNS_RSA=1000 RUNS_SMALL=1000 RUNS_LARGE=100 \
  WARMUP=1 scripts/run_benchmarks.sh gcc
```

Bonus GCM vs CTR+HMAC + tag-failure timing (already run 2026-12-13):

```bash
cd lab03
scripts/bench_ctrhmac.sh gcc
```

Windows (data committed 2026-11-10; reproduce with the wrapper):

```bat
cd lab03
set "OPENSSL_ROOT_DIR=D:\cryptolibrary"
scripts\run_benchmarks.bat msvc
```

The wrapper pins CPUs 0-3, sets the High performance plan, and writes the CSV,
`summary_msvc.csv` and three plots under `output\windows\benchmarks\`. Override
`RUNS_RSA`, `RUNS_SMALL`, `RUNS_LARGE`, `WARMUP`, `THREADS`, `PIN_MASK` or
`OUT_DIR`; use `PIN_MASK=0` to disable affinity.

## Residual risk

- Windows MSVC and MinGW GCC/Clang build/KAT/CTest logs now exist, but none of
  them includes the sixth `bench_ctrhmac` test.
- OpenSSL is the sole implementation; the two KAT vectors and OpenSSL CLI
  interoperability are the independent checks.
- Benchmarks are single-host and indicative; 100 MiB runs use 30 samples
  instead of the policy's 100.
- The PDF/archive package is still missing, so the submission is not final.

## Update 2026-11-10

- OpenSSL requirement relaxed from exact 4.0.2 to **4.0.x or newer**; the
  installed `D:\cryptolibrary` is 4.0.3 and now configures. The Linux
  auto-detect accepts any `4.0.N` header.
- `scripts/run_benchmarks.bat` added; Windows MSVC benchmark CSV, summary and
  plots are committed.
- Manual OAEP (MGF1-SHA-256 + XOR masking + constant-time padding check) is
  implemented and passes Ubuntu and MSVC; the +5 bonus is claimed. The MinGW
  GCC log predates these tests.
- AES-256-CTR + HMAC-SHA256 comparison is implemented and unit-tested; the
  hybrid-analysis bonus is 8/10 because it is not benchmarked and has no
  failure-timing study.
- `build_windows.bat` now copies `LastTest.log` and runs the KAT into
  `output/windows/test_results/` automatically. MSVC and MinGW GCC logs are
  committed.
- Report identity filled. Remaining: PDF/archive.

## Regrade 2026-11-11

Rechecked the current Ubuntu GCC and Clang build trees: `ctest` passes 5/5 on
both. The committed Windows MSVC and MinGW GCC evidence shows KAT 2/2 and
CTest 5/5; benchmark CSVs, summaries and grouped plots are present.

**Result:** **99/100 core + 13 bonus** (112/115 additive). The remaining core
deduction is the missing PDF/archive; the bonus deduction is the unbenchmarked
CTR+HMAC comparison and absent failure-timing study. No redundant Lab 3
documentation was found.

## Regrade 2026-12-13

Rechecked Ubuntu GCC: KAT 2/2, `ctest` 6/6 (the new `bench_ctrhmac` smoke test).
The CTR+HMAC suite now measures throughput at 1 KiB/1 MiB/100 MiB and
tag-failure timing at the first/middle/last tag byte. GCM is 5.5×/7.5× faster
at 1 MiB, and failure timing is position-independent (spread ≤0.003 ms).
Hybrid-analysis bonus 15/15.

**Result:** **99/100 core + 15 bonus = 114/115**; the only remaining core
deduction is the missing PDF/archive. Windows evidence now includes MSVC
(2026-12-10) and MinGW GCC/Clang (2026-12-09) at 5/5 + KAT 2/2; only the
Linux-only `bench_ctrhmac` test is absent there.

