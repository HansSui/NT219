# History

- 2026-12-04 — Lab 5 P-384/SHA-384 (+5) added. `keyio` generates/validates
  `secp384r1`; `ecdsa` selects SHA-384 and 48-byte raw components; the CLI
  accepts `ecdsa-p384`, rejects a mismatched `--hash`, and keeps DER as the
  default. The formula path stays P-256-only and rejects P-384. KAT is now 4/4
  with the RFC 6979 A.2.6 P-384 byte-exact vector. Rebuilt and reran `ctest`
  6/6 against course OpenSSL 4.0.2 and system 3.5.5; Ubuntu evidence
  regenerated. Benchmarks were not run; Windows was not run.
- 2026-12-03 — Lab 5 implemented in `lab05/` (`sigtool`): ECDSA-P256/SHA-256
  with RFC 6979 via OpenSSL EVP, RSA-PSS-3072/SHA-256/salt-32, PEM/DER keys,
  DER/raw/base64 signatures, batch verify, KAT, benches and scripts. Added the
  formula-level +15 path (EC arithmetic, Fermat inversion, modexp, PSS,
  HMAC-DRBG), explicitly non-constant-time and non-default. Ubuntu GCC build
  and `ctest` 6/6 pass against OpenSSL 4.0.2 and system 3.5.5; KAT 3/3 (RFC
  6979 A.2.5 byte-exact, OpenSSL ECDSA cross-check, OpenSSL RSA-PSS
  verify-only). Evidence is in `lab05/output/ubuntu/test_results/`. Benchmarks
  were not run per user instruction; Windows was not run. Fixed two formula
  bugs found by the KAT:
  a missing RFC 6979 step-h HMAC and PSS DB top-bit clearing after the mask.
  Docs: `README.md`, `BENCHMARKS.md`; no `REPORT.md`, no P-384.
- 2026-12-03 — Lab 4 `run_benchmarks.bat` fixed: it runs the built
  `hashtool.exe` (not a compile step), now prefers `py -3` because the MinGW
  `python` lacks matplotlib, and skips plots with a warning if matplotlib is
  missing. Reduced smoke run produced CSV/summary/4 PNGs; full matrix pending.
- 2026-11-02 — Blueprint for Labs 1–6 written in `docs/blueprint/`.
- 2026-11-05 — Lab 2 Ubuntu finalized (KAT 9/9, CTest 4/4, OpenSSL cross-check,
  1000/100/30 benchmark). Windows rerun still open.
- 2026-11-06 — Set `.opencode/agents/main.md` as the project primary agent,
  added OpenCode project config and this memory. Read Lab 3 brief and planned
  `lab03/` (OpenSSL implementation).
- 2026-11-07 — Lab 3 implemented in `lab03/` with OpenSSL: keygen PEM/DER/meta,
  OAEP-SHA256 + label, hybrid AES-GCM envelope, KAT 2/2, `ctest` 5/5. Linux
  verified; Windows not run here.
- 2026-11-07 — Lab 3 pinned to OpenSSL 4.0.2: CMake rejects other versions,
  Linux build auto-detects the local 4.0.2 prefix, GCC/Clang tests and the
  benchmark were rerun against `libcrypto.so.4`.
- 2026-11-07 — Lab 3 benchmark protocol: 4 worker threads, `taskset -c 0-3`,
  1000 runs for ≤1 MiB and 100 for 100 MiB, per-size run counts. GCC benchmark
  and plots regenerated.
- 2026-11-09 — Lab 2 plot is now a grouped bar chart comparing encrypt,
  decrypt and total (aggregate both directions) per size; Ubuntu and Windows
  combined summaries regenerated. The six older Windows per-size plots were
  left unchanged.
- 2026-11-09 — Reconciled the six-lab documentation with current implementation
  status; clarified Lab 4 certificate validation, Lab 5 timing language, Lab 6
  ML-KEM implicit-rejection and key-format semantics, and the archive binary
  requirement conflict.
- 2026-11-09 — Regraded Labs 1–3 on Ubuntu (Lab 1 KAT 29/29 ctest 2/2; Lab 2
  KAT 9/9 ctest 4/4; Lab 3 KAT 2/2 ctest 5/5). Converted Lab 3 plots to grouped
  bars with CI/value labels, added labels to Lab 2's summary, reconciled Lab 3
  report/benchmark tables with the committed CSV, and wrote
  `docs/missing/lab3.md`. Windows and report PDFs still unverified.
- 2026-11-10 — Lab 3 Windows evidence: `build_windows.bat` now saves CTest and
  KAT logs under `output/windows/test_results/`; MSVC 5/5 + KAT 2/2 and MinGW
  GCC 5/5 + KAT 2/2 are committed. Manual OAEP added (OAEP 36/9, hybrid 36/6).
- 2026-11-09 — Relaxed the Lab 3 OpenSSL gate from exact 4.0.2 to >= 4.0 so the
  installed `D:\cryptolibrary` 4.0.3 works; the Linux auto-detect now accepts any
  4.0.x header. Added `lab03/scripts/run_benchmarks.bat` and filled the Lab 2/3
  report identity. Windows build/benchmark still unrun.
- 2026-11-09 — Fixed MinGW Windows OpenSSL discovery for the nested
  `D:\cryptolibrary\libs\openssl\gcc` prefix and linked the required Windows
  system libraries for Lab 2 oracle targets and Lab 3. Lab 2 and Lab 3 now
  build and pass CTest locally with OpenSSL 4.0.3.
- 2026-11-09 — Fixed `lab01/scripts/package_lab1.py` self-recursion when staging
  `output/` under `output/package/` (the evidence copy now ignores `package`).
  Packaged Lab 1 with the student identity into
  `lab01/output/package/lab01-submission.zip` (5.5 MiB, 255 files); generated
  output is not committed.
- 2026-11-10 — Synced docs with the committed Windows work: Lab 2 benchmark
  rerun (6.58/6.44/8.64 MiB/s) and partly noisy OpenSSL throughput, Lab 3
  manual OAEP + CTR+HMAC (regrade 99 core + 13 bonus), refreshed `AUDIT.md`,
  READMEs, blueprints and missing audits. Corrected stale identity/PDF,
  Windows-log and MinGW-test-suite claims. Re-ran Linux GCC builds: Lab 1
  `ctest` 2/2, Lab 2 `ctest` 4/4, Lab 3 `ctest` 5/5.
- 2026-11-11 — Rechecked Lab 3 `BENCHMARKS.md`/`REPORT.md` against the committed
  `summary_gcc.csv` and `summary_msvc.csv`; both tables were stale after the
  later benchmark reruns. Updated all rows, ratios and GB/s figures, and
  recorded the remaining Windows/MinGW evidence gaps.
- 2026-11-15 — Expanded `lab02/REPORT.md` and `lab03/REPORT.md` to match the
  Lab 1 report structure (requirements mapping, testing/benchmark methodology,
  robust statistics, security threat model, rubric/checklist, lessons,
  evidence catalog, integrity statement) and normalized metadata/section
  formatting across all three reports. All numbers were traced to the committed
  CSVs/logs; Windows caveats (pre-OpenSSL CTest logs, no run-time log, stale
  MinGW logs) remain explicit. Re-ran Linux verification: Lab 1 ctest 2/2,
  Lab 2 ctest 4/4 + KAT 9/9, Lab 3 ctest 5/5 + KAT 2/2.
- 2026-11-15 — Embedded benchmark figures in the reports and added the missing
  own-vs-OpenSSL comparison. New `lab02/scripts/plot_compare.py` reads both
  `summary_robust.csv` files per platform and writes
  `graphs/compare_openssl_vs_own_{ubuntu,windows}.png` (median throughput, log
  scale, speedup in tick labels). `lab02/REPORT.md` now shows the two summary
  charts plus the two comparison charts; the stale "six per-size Windows plots"
  claim was removed (those PNGs are deleted). `lab03/REPORT.md` embeds its six
  existing RSA/hybrid plots and its benchmark commands were corrected to the
  scripts' actual `--input/--out` usage. No numbers were regenerated; the
  comparison charts are plotted from the committed summaries. The two Lab 2
  summary PNGs were regenerated as well: the Windows one was stale (showed the
  pre-rerun 6.7/7.0/7.1 MiB/s), and `plot_bench.py` now leaves headroom so the
  legend no longer covers bar labels.
- 2026-11-15 — Implemented Lab 2 Bonus C with AES-NI for AES-128 CTR
  (`src/aesni.*`, runtime CPUID/`__builtin_cpu_supports`, 4 blocks per loop,
  software fallback for 192/256, non-x86 and counter wrap). Added
  `bench --impl auto|soft|ni`, an AES-NI-vs-software equivalence test, and
  `scripts/plot_aesni.py`. GCC 15.2 and Clang 21.1 pass `ctest` 4/4 and KAT
  9/9 (unit 370 assertions/12 cases); new logs in
  `output/ubuntu/test_results/*_2026-11-15.txt`. 1-thread comparison at
  1 MiB/100 MiB/1 GiB: 87.4x/67.2x/77.6x encrypt, 83.0x/65.5x/72.6x decrypt,
  evidence under `output/ubuntu/benchmarks/aesni/1t/`. Updated `REPORT.md`
  (§3.4, §6.7, §7.7, rubric 120), `BENCHMARKS.md`, `README.md`, the benchmark
  scripts (`IMPL`, `--impl`) and the Lab 2 audit/blueprint. No Windows AES-NI
  run; MSVC `__cpuid` path is compiled but unverified.
- 2026-11-18 — Lab 4 implemented in `lab04/` (`hashtool`): OpenSSL EVP
  SHA-2/SHA-3/SHAKE with `--outlen` in bits, stream/mmap hashing, 31-vector KAT,
  X.509 extraction with one-link signature verification, own SHA-256
  length-extension, MD5 PNG collision and identical-prefix certificate
  fallback, plus benchmarks/plots. Ubuntu GCC 15.2 and Clang 21.1.8 with
  OpenSSL 4.0.2 pass `ctest` 5/5; system OpenSSL 3.5.5 compatibility build also
  5/5. Benchmark (GCC 4.0.2, warm tmpfs, 1000/100/30): 1 GiB SHA-256
  1370–1440 MB/s, SHA-512 639–663, SHA3-256 386–405, SHA3-512 216. Evidence in
  `lab04/output/ubuntu/`. Open: real TLS host, Windows MSVC/MinGW, full
  chosen-prefix +10 (fallback only; not claimed).
- 2026-11-19 — Lab 4 benchmark analysis added as an executed Jupyter notebook
  (`lab04/analysis/benchmark_analysis.ipynb`): table, ranking and the four
  plots, importing `scripts/plot_bench.py` so it cannot drift from the committed
  PNGs. Executed with `uvx --from jupyterlab --with matplotlib`; no new repo
  dependency and no pandas. `BENCHMARKS.md`/`README.md` point to it.
- 2026-11-27 — Reviewed and fixed the LaTeX reports for Labs 1–3: section
  numbering now prints `chapter.section` (so every `§x.y` reference resolves),
  figure captions use `\thefigure` instead of hard-coded `Hình 6.x`, the TOC
  chapter box fits `VIII`/`IX`, Lab 1's benchmark environment table and text now
  match the committed `bench_environment.txt` (governor `performance`,
  CPU pinning, High performance/AC), the cover shows `\ReportClass`, and wrong
  cross-references (`§9.2`, `§7.1`) were corrected. `\texttt` now breaks only at
  path separators, which removes the mid-word splits in the requirement tables.
  PDFs were not regenerated.
- 2026-11-28 — Audited Lab 4 and wrote `docs/missing/lab4.md`. Ubuntu state
  re-verified: `ctest` 5/5, KAT 31/31, `md5` rejected. Only core gap is the TLS
  deployment (8 self-deducted points); Windows build/test and benchmark are
  optional and scripted; full chosen-prefix (+10) is marked as skip. Document
  includes the exact Windows checklist, the local-CA TLS fallback, the YAGNI
  list and the regrade (97 → 105 after TLS). No Lab 4 code changed.
- 2026-12-12/13 — Lab 6 implemented and Ubuntu-verified with OpenSSL 4.0.2
  (ML-DSA-44/65, ML-KEM-512/768, PQ cert, KAT 2/2, CTest 6/6). Lab 2 benchmarks
  confirmed against the 30/100/30 × 1000/1/1 matrix; Lab 3 defaults changed to
  30/30/100 runs but committed 100 MiB evidence still needs a rerun. Labs 5/6
  benchmark threshold moved to 8 MiB (30 × 1000), so their committed 8 MiB rows
  need a rerun. Lab 4 demos now build `md5_fastcoll` from the local
  `/home/han-sui/Downloads/hashclash` checkout via `scripts/build_fastcoll.sh`
  (no Autotools/Boost) and re-verify the PNG and certificate collisions.
