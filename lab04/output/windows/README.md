# Windows evidence

MSVC CTest and KAT evidence is saved under `test_results/`
(`ctest_msvc.txt` 5/5, `kat_msvc.txt` 31/31). The complete benchmark CSV,
summary and plots are also present under `benchmarks/` and are compared with
Ubuntu in `../../BENCHMARKS.md`.

`scripts\run_benchmarks.bat` is **not** a build step: it runs the already-built
`build\windows-msvc\Release\hashtool.exe`. Build first:

```bat
cd lab04
scripts\build_windows.bat msvc
```

Then run the benchmark:

```bat
set "OPENSSL_ROOT_DIR=D:\cryptolibrary"
scripts\run_benchmarks.bat msvc
```

The benchmark script uses `py -3` when available. The MinGW `python` on PATH
has no `pip`/`matplotlib`; if matplotlib is missing, the script still writes
the CSV and summary and skips plots with a warning. Outputs:
`bench_windows_msvc.csv`, `summary_windows_msvc.csv`, and `graphs/*.png`.
No run-time environment log was captured, so do not infer CPU, OpenSSL, power
plan, affinity or priority from the CSV.
