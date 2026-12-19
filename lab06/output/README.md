# Lab 6 evidence

## Ubuntu (GCC 15.2, OpenSSL 4.0.2)

- `test_results/kat_gcc.txt` — `pqtool --kat kat/pq_vectors.json`
- `test_results/ctest_gcc.txt` — all six CTest entries
- `benchmarks/bench_environment.txt` — host, compiler, pinning, matrix
- `benchmarks/bench_ubuntu_gcc_*.csv` — raw rows per algorithm
- `benchmarks/summary.csv` — mean/median/SD/95% CI/CV
- `benchmarks/graphs/` — latency and keygen plots

Reproduce:

```bash
cd lab06
OPENSSL_ROOT_DIR="$HOME/CryptoLib/lib/openssl/gcc" scripts/build_linux.sh gcc
./build/ubuntu-gcc/pqtool --kat kat/pq_vectors.json
(cd build/ubuntu-gcc && ctest --output-on-failure)
scripts/run_benchmarks.sh gcc
```

## Windows

Windows MSVC, MinGW GCC, and MinGW Clang CTest (`6/6`) and KAT (`2/2`) results
from `scripts/build_windows.bat` are saved under `windows/test_results/`.
Windows benchmark CSVs (720 rows, 2026-12-19), `summary.csv`, and `graphs/` are
saved under `windows/benchmarks/` (note: `bench_environment.txt` was missing for
that run; `scripts/run_benchmarks.bat` now writes it).

## Cross-OS Comparison (`compare/`)

- `compare/cross_platform_summary.csv` — 24 matched Ubuntu vs Windows rows (mean + median)
- `compare/graph/*.png` — 9 Lab 1-style comparison charts and ratio heatmaps
- Regenerate: `python3 scripts/plot_crossplatform.py`
