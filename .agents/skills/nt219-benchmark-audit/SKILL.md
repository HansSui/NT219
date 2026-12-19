---
name: nt219-benchmark-audit
description: >-
  Builds Lab 1-style cross-OS benchmark comparisons (summary CSV, grouped bars,
  scaling curves, viridis and diverging ratio heatmaps), audits NT219 lab builds,
  CTest, KAT, CSV integrity, POSIX 0600 private-key hygiene, unified REPORT.md
  files, and assembles/verifies the combined UIT XeLaTeX report. Use when adding
  or regenerating cross-platform charts, verifying all labs, updating benchmark
  scripts, refreshing REPORT.md, or rebuilding report/report.pdf.
---

# NT219 Cross-OS Comparison, Lab Audit & Report Workflow

## 1. Cross-OS Comparison Chart Convention

Match `lab01/scripts/plot_crossplatform.py` and `lab04/scripts/plot_crossplatform.py`:

- **Outputs:** `output/compare/cross_platform_summary.csv` and
  `output/compare/graph/*.png` (`dpi=150`, `matplotlib.use("Agg")`).
- **Python env:** Check `matplotlib` availability; on this host,
  `/home/han-sui/ENTER/bin/python3` provides `matplotlib`.
- **Palette & style:**
  - Ubuntu: `#e07b39` (solid line `-`)
  - Windows: `#2b6cb0` (dashed line `--`)
  - Algorithm line colors: `("#2b6cb0", "#e07b39", "#2f855a", "#b83280")`
  - Platform heatmaps: `viridis`
  - Ratio heatmaps (`Windows / Ubuntu`): `TwoSlopeNorm(vcenter=1.0, vmin=min(0.9, low), vmax=max(1.1, high))` with `RdYlGn` (throughput) and `RdYlGn_r` (latency)
- **Readability checks:**
  - Compute luminance-aware cell text color (white on dark cells, dark on light cells) for **all** heatmaps including diverging ratio heatmaps.
  - Anchor bar value annotations at `y = height + error` (never bare `height`) so labels never collide with 95% CI error-bar caps.
  - Include a footer `NOTE` documenting host/compiler differences and any noisy/missing-metadata caveats (never claim an OS-only causal result).
- **Visual QA:** Open representative generated PNGs (bars, line plots, platform heatmap, ratio heatmaps) with `read_file` before finishing.

## 2. Benchmark & Summary Integrity Audit

1. **Check for live CPU-heavy jobs first:** Before running timed benchmarks against committed CSVs, check for active background jobs (e.g., `lab04/demos/chosen_prefix_cert/cpc_work/` HashClash). If active, run only memory-only probes (`/usr/bin/time -v` with `--runs 1 --ops 1 --warmup 0`) and `OUT_DIR=/tmp/...` smoke tests.
2. Verify every raw `bench_*.csv` has:
   - Expected row count & `ops` count matching `AGENTS.md` §4 policy.
   - Zero empty cells, `NaN`, `Inf`, or non-positive timings.
3. Verify `cross_platform_summary.csv` ratios match source summaries within rounding tolerance (`< 0.01`).
4. Flag high-CV / outlier runs honestly (e.g., Windows throttling spikes) in report prose and chart footnotes rather than smoothing data.

## 3. Build, Security & Script Pitfalls

- **POSIX `0600` for sensitive outputs:** Write private keys and KEM shared secrets using `util::writePrivateFile` (`open(..., O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR)` + `fchmod(fd, S_IRUSR | S_IWUSR)` on POSIX), so existing `0644` files are tightened atomically; assert `stat -c '%a' == 600` in `tests/cli_test.sh`.
- **Unified `bench_environment.txt` schema:** Log `timestamp`, `kernel`/`os`, `cpu`, `logical_cpus`, `governor`/`power_plan`, `pin_cpus`/`affinity_mask`, `openssl_lib` (Linux), and `peak_rss_kb` (where `/usr/bin/time` exists) across both `.sh` and `.bat` runners.
- **Stale `CMakeCache.txt`:** Drop cache in `scripts/build_linux.sh` if cached `OPENSSL_CRYPTO_LIBRARY` disappears (`! -e "$cached"`) or mismatches `OPENSSL_ROOT_DIR`.
- **`OPENSSL_CONF`:** Prefer `if [[ ! -r "${OPENSSL_CONF:-}" && -r /etc/ssl/openssl.cnf ]]; then export OPENSSL_CONF=/etc/ssl/openssl.cnf; fi` over `${OPENSSL_CONF:-...}`.
- **Windows `.bat` metadata:** Never use `!var!` without `EnableDelayedExpansion`; use `%var%`. Always write `bench_environment.txt` and switch/restore High performance power plan (`SCHEME_MIN`).
- **Clang on GCC-16-header-less hosts:** Pass `-DCMAKE_CXX_FLAGS="--gcc-install-dir=/usr/lib/gcc/x86_64-linux-gnu/15"` when verifying Clang builds.
- **Read-only `.git` recovery:** If `git checkout` cannot create `index.lock`, restore tracked bytes with `git show <rev>:<path>` and confirm SHA-256 hashes.

## 4. Unified `REPORT.md` Audit Checklist

Check all six `lab0N/REPORT.md` files for:
- Exact top-level sections: `## Mục lục` and `## 1.`–`## 11.`
- Sequential `### Phụ lục A`..`D` lettering
- Accurate `**Ngày cập nhật:**` date
- Zero stale claims (old row counts, deleted evidence filenames, obsolete "pending rerun" disclaimers, summary-vs-table ratio mismatches)
- Every cited relative evidence path (`output/`, `demos/`, `kat/`, `scripts/`, `src/`) resolves on disk

## 5. Combined UIT XeLaTeX Report Checklist (`report/report.tex`)

1. Re-sync `docs/picture_report/labNN_*.png` from `labNN/output/` before compiling.
2. Check `\l@chapter` width is `3.2em` (fits `VIII`/`IX`), `\graphicspath` is relative, and `\fancyhead[L]` covers the full lab range.
3. Add `\allowbreak` inside long `\texttt{...}` paths and transpose wide multi-lab tables (labs as rows) to avoid `Overfull \hbox`.
4. Omit rubric self-assessment tables inside per-lab chapters; never fabricate `[Tên giảng viên]`, unlogged metadata, or ACVP status.
5. Compile sequentially (never in parallel with editing `report.tex`):
   `cd report && latexmk -xelatex -interaction=nonstopmode report.tex`
   If `Runaway argument` appears in `report.aux`/`report.out`, delete stale aux files (`report.aux report.out report.toc report.lof report.lot report.fls report.fdb_latexmk report.xdv report.log`) and recompile.
6. Verify: `0` errors, `0` `Overfull \hbox`, `0` undefined references/citations, `Pages >= 60`, and every chart in `docs/picture_report/` (besides `uit_logo.png`) appears in `\includegraphics` exactly once.
7. Render representative pages with `pdftoppm -png -r 110` and inspect with `read_file`, then remove temp PNGs and run `latexmk -c`.
