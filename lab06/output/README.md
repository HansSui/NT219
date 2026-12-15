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

`scripts/build_windows.bat` and `scripts/run_benchmarks.bat` exist, but no
Windows evidence is committed; Windows CTest and benchmark results are open.
