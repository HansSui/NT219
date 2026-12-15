# Conventions

Last updated: 2026-12-13

- C++17, CMake ≥ 3.16, out-of-source builds.
- Warnings: `-Wall -Wextra` (MSVC `/W4`). Release optimization in scripts.
- UTF-8 arguments; use `std::filesystem::u8path` for file paths on Windows.
- Binary-safe `--in`/`--out`; stdout hex for ciphertext, file output raw unless
  `--encode` overrides.
- CLI shape follows `docs/course-objectives.txt`: `tool <command> [--in|--text]
  [--out] [--encode hex|base64|raw] [--kat FILE] [--verbose]`.
- Crypto failures are fail-closed: validate first, write output only after
  success, and do not leak which check failed.
- Tests: vendored Catch2 `tests/catch.hpp`, one CTest per unit suite, KAT and CLI
  tests registered with `add_test`.
- Evidence: `output/<platform>/{test_results,benchmarks}`; scripts print the
  environment/compiler they used.
- Benchmark matrix (Labs 2, 3, 5, 6): 30 runs × 1000 ops up to 8 MiB; 100 MiB =
  100 runs × 1 op; 1 GiB = 30 runs × 1 op. Lab 4 uses 1000/100/30 runs at
  1 MiB/100 MiB/1 GiB.
- Reuse `lab01/src/minijson.hpp` for JSON parsing rather than adding a library.
- Comments explain *why* only; mark deliberate ceilings with
  `shortcut: <limit>, <upgrade path>`.
