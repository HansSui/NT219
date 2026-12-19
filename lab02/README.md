# Lab 2 — AES-128 Implementation in Pure C++ (CTR Mode)

`aestool` is a pure C++17 implementation of AES (128/192/256) and the NIST
SP 800-38A CTR mode. CTR is the required Lab 2 mode; XTS is Bonus B and the
AES-NI fast path is Bonus C. No external cryptographic library is linked into
`aes_core` or `aestool`; OpenSSL is used only by the test-only `test_crossval`
and `bench_openssl` targets. AES-NI uses compiler intrinsics (`wmmintrin.h`)
and is compiled per function, so the library still builds on CPUs without it.

> **Status:** the code, Ubuntu KAT/CTest logs and benchmarks are current.
> Ubuntu GCC 15.2 KAT/CTest logs were refreshed on 2026-11-05; the benchmark
> (30/100/30 runs, 1000/1/1 ops, 4 threads, CPUs 0-3) was rerun on 2026-12-09
> and records `bench_environment.txt`. Windows KAT/unit logs are valid; the
> Windows benchmark was rerun on 2026-12-09, but the CTest/cross-validation
> logs and `test_results/environment.txt` still predate the OpenSSL switch.
> The Windows benchmark environment log exists but its OS/CPU/power-plan
> fields are unresolved placeholders. No benchmark numbers are fabricated.

---

## Directory structure

```
lab02/
├── CMakeLists.txt              CMake C++17, MSVC / GCC / Clang
├── README.md                   this file
├── REPORT.md                   Vietnamese lab report and self-grade
├── BENCHMARKS.md               benchmark matrix, protocol and CSV format
├── src/
│   ├── AES.hpp / AES.cpp       pure C++ FIPS-197 AES core
│   ├── aesni.hpp / aesni.cpp   AES-NI CTR fast path (bonus C)
│   ├── modes.hpp / modes.cpp   CTR (required) + XTS (bonus B)
│   ├── minijson.hpp            zero-dependency JSON parser
│   └── main.cpp                aestool CLI
├── tests/
│   ├── catch.hpp               Catch2 v2.13.10 single header
│   ├── test_aes.cpp            FIPS-197, S-box, key validation
│   ├── test_ctr.cpp            SP 800-38A CTR, overflow, XTS
│   ├── test_crossval.cpp       OpenSSL oracle parity
│   ├── bench_openssl.cpp       OpenSSL throughput oracle (test-only)
│   ├── cli_test.sh             Linux CLI tests
│   └── cli_test.cmake          Windows CLI tests
├── kat/vectors.json            9 official/derived KAT vectors
├── scripts/                    build, benchmark, summarise, plot
└── output/
    ├── ubuntu/benchmarks/      Ubuntu GCC benchmark data, summary and combined plot
    ├── windows/
    │   ├── test_results/       MSVC / MinGW GCC / MinGW Clang evidence
    │   └── benchmarks/         Windows MSVC benchmark, summary, plots, audit
    └── compare/                Windows-vs-Ubuntu summary and charts
```

---

## Dependencies

| Dependency | Version | Notes |
|---|---|---|
| C++ standard | C++17 | GCC 15.2, Clang 21.1, MSVC 19.51, MinGW GCC 16.2 |
| CMake | ≥ 3.16 | verified with 3.29 on Windows and 4.x on Ubuntu |
| OpenSSL | 3.5.5+ | **oracle only**, linked to `test_crossval` and `bench_openssl` |
| Catch2 | 2.13.10 | vendored, offline |
| Python | 3.8+ | optional statistics/plots |

`ENABLE_CROSSVAL=ON` (default) makes CMake **fail** if OpenSSL is missing.
Use `-DENABLE_CROSSVAL=OFF` only for a correctness-only build; that build
does not satisfy the cross-validation requirement.

Ubuntu: `sudo apt install -y build-essential cmake libssl-dev python3-matplotlib`.
The build uses the global OpenSSL; set `OPENSSL_ROOT_DIR` only for a custom
prefix.

---

## Build and test

### Ubuntu

```bash
cd lab02
scripts/build_linux.sh gcc          # or: scripts/build_linux.sh clang
./build/ubuntu-gcc/aestool --kat kat/vectors.json
(cd build/ubuntu-gcc && ctest --output-on-failure)
```

Expected current counts: `9 passed, 0 failed` and `4/4` CTest tests.

### Windows

From “x64 Native Tools Command Prompt for VS” (plain `cmake` or helper script):

```bat
cd lab02
cmake -S . -B build\cmake-msvc -A x64
cmake --build build\cmake-msvc --config Release --parallel
ctest --test-dir build\cmake-msvc -C Release --output-on-failure
build\cmake-msvc\Release\aestool.exe --kat kat\vectors.json
```

Or with the helper script:

```bat
cd lab02
scripts\build_windows.bat msvc      rem or: gcc / clang
```

CMake reads `OPENSSL_ROOT_DIR` from the environment (or `-DOPENSSL_ROOT_DIR=...`
/ vcpkg `-DCMAKE_TOOLCHAIN_FILE=...`) and resolves multi-compiler bundles under
`OPENSSL_ROOT_DIR\libs\openssl\<compiler>` automatically. It links dynamically
against OpenSSL DLLs when available (falling back to static `.lib`/`.a` with
Windows system libraries) and prepends OpenSSL's and MinGW's `bin\` directories
to `PATH` for `ctest`. When running `test_crossval.exe` or `bench_openssl.exe`
directly outside `ctest` against a DLL OpenSSL install, keep `bin\` on `PATH`.

> **Linking note:** `aes_core` is built as a static library (`aes_core.lib` /
> `libaes_core.a`). If `find_package(OpenSSL)` picks up an incompatible
> OpenSSL (e.g. from Conda), pass `OPENSSL_ROOT_DIR=/path/to/openssl` (Linux) or
> `set OPENSSL_ROOT_DIR=C:\path\to\openssl` (Windows).

Windows evidence: MSVC, MinGW GCC and MinGW Clang each passed `9/9` KAT and
`4/4` CTest in the pre-OpenSSL run. The MSVC benchmark was rerun on 2026-12-09;
the CTest/cross-validation logs still need a rerun after the oracle switch.
See `output/windows/test_results/`.

---

## CLI

### CTR encryption and decryption

```bash
./build/ubuntu-gcc/aestool encrypt --mode ctr \
  --key-hex 2b7e151628aed2a6abf7158809cf4f3c \
  --iv-hex f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff \
  --text "Hello World" --out ct.bin

./build/ubuntu-gcc/aestool decrypt --mode ctr \
  --key-hex 2b7e151628aed2a6abf7158809cf4f3c \
  --iv-hex f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff \
  --in ct.bin --out msg.bin
```

`--nonce` and `--nonce-hex` are aliases for the CTR counter / XTS data unit.
`--key` + `--key-hex` together is rejected, as are multiple IV sources.

### Encodings

```bash
# Write base64 ciphertext, then decode it before decryption.
aestool encrypt --mode ctr --key-hex ... --iv-hex ... \
  --text "data" --encode base64 --out ct.b64
aestool decrypt --mode ctr --key-hex ... --iv-hex ... \
  --decode base64 --in ct.b64 --out pt.bin
```

With `--out` the default is raw bytes; without `--out` the default is hex.
`--out-hex` still prints hex to stdout.

### XTS (Bonus B)

The XTS key is `K1 || K2` (32/48/64 bytes); `--iv` is the 16-byte data unit.

```bash
./build/ubuntu-gcc/aestool encrypt --mode xts \
  --key-hex 000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f \
  --iv-hex 01000000000000000000000000000000 \
  --in msg.bin --out ct.bin
```

Sizes that are not a multiple of 16 bytes use IEEE P1619 ciphertext stealing.

### AES-NI (Bonus C)

`aesni::available()` checks the CPU at run time (`__builtin_cpu_supports` on
GCC/Clang, `__cpuid` on MSVC). AES-128 CTR automatically uses the AES-NI path
when it is available; AES-192/256 and non-x86 hosts fall back to table-based
AES. The fast path reuses the existing 128-bit key schedule and encrypts four
counter blocks per iteration. To compare both implementations single-threaded:

```bash
THREADS=1 IMPL=soft OUT_DIR=output/ubuntu/benchmarks/aesni/1t/soft scripts/run_benchmarks.sh gcc
THREADS=1 IMPL=ni   OUT_DIR=output/ubuntu/benchmarks/aesni/1t/ni   scripts/run_benchmarks.sh gcc
python3 scripts/plot_aesni.py
```

### KAT

```bash
./build/ubuntu-gcc/aestool --kat kat/vectors.json
```

Expected: `9 passed, 0 failed`. Unsupported KAT modes are counted as skipped
and make the command exit nonzero.

### Benchmark

```bash
./build/ubuntu-gcc/aestool bench --mode ctr --size 1048576 --runs 30 --ops 1000 \
  --warmup 1.0 --threads 4 --verbose --out bench_1MB.csv
```

`--runs` is the number of samples and `--ops` is the number of encryptions and
decryptions per sample (default: 1). The benchmark scripts use 30 runs x 1000
ops for 1 MiB and one op per run for larger sizes. `--warmup` is wall-clock
seconds on a cache-resident prefix; `--threads` only applies to `bench` and
defaults to 4 in the benchmark scripts (`THREADS=1` gives the single-thread
baseline). `--impl auto|soft|ni` selects the AES
implementation for the benchmark: `auto` uses AES-NI when the CPU supports it
and a 128-bit key is used, `soft` forces table-based AES, and `ni` fails on
unsupported CPUs or non-128-bit keys. The benchmark scripts default to
`IMPL=soft` so re-running them reproduces the report's software baseline;
use `IMPL=ni` for the comparison. Unknown bench options are rejected. `--verbose` prints a
`progress:` line to **stderr** with runs completed, percentage, elapsed time
and ETA, plus a final `bench: completed ... in ...` line. The CSV records the
per-sample op count; the benchmark scripts enable `--verbose` automatically.

---

## Correctness and security summary

- FIPS-197 AES-128/192/256 transformations are manual; the state is
  column-major.
- CTR uses a 128-bit big-endian counter and fails closed on overflow.
- Partial final blocks are XORed without padding.
- The raw key is wiped and released after key expansion; `AES::~AES()` wipes
  the round keys with volatile writes.
- The S-box table is not constant-time; `AES::sbox_computed()` provides a
  table-free reference for analysis but is not used on the main path.
- AES-NI CTR is constant-time with respect to the data (table-free `aesenc`);
  the counter increment and XOR are data-independent. AES-192/256 stay on the
  table-based path.
- CTR has no authentication and is malleable; use an AEAD or
  Encrypt-then-MAC when integrity is required.
- CTR/XTS IVs must be unique per key. The CLI cannot enforce this without
  shared state; the contract is documented in `REPORT.md` §7.2.
- CLI inputs are read whole-file. A 1 GiB input needs roughly 3 GiB peak;
  streaming is listed as remaining work.

See `REPORT.md` for the full design, test methodology, performance tables,
security analysis and self-grade.

---

## Evidence and limitations

| Item | Status |
|---|---|
| Windows MSVC / MinGW GCC / MinGW Clang KAT | 9/9 logged; valid (oracle-independent) |
| Windows MSVC / MinGW GCC / MinGW Clang CTest + cross-validation | pre-OpenSSL logs; rerun with OpenSSL |
| Windows MSVC benchmark | 30/100/30 rows (2026-12-09), summary + comparison plots, `AUDIT.md`; env log has unresolved OS/CPU/power fields |
| Ubuntu test/KAT logs | committed, 9/9 KAT and 4/4 CTest on GCC 15.2 (2026-11-05; post-AES-NI logs 2026-11-15); no separate Clang logs |
| Ubuntu benchmark CSV | 30/100/30 runs (1000/1/1 ops) on GCC 15.2, 4 threads, CPUs 0-3, `bench_environment.txt`; 1 MiB CV 16.2% |
| OpenSSL throughput comparison | Ubuntu rerun (2026-12-17) and Windows rerun (2026-12-19, `--ops`: 30x1000 / 100x1 / 30x1) under `output/*/benchmarks/openssl/`; Windows 1 MiB/1 GiB flagged `noisy` (CV 25.6% / 36.1%), report uses median |
| Plots | Summary + own-vs-OpenSSL comparison per platform; Windows-vs-Ubuntu comparison under `output/compare/` |
| AES-NI (bonus C) | Ubuntu GCC 15.2, 1 thread, `--impl soft` vs `--impl ni` complete under `powersave` (12–13/12) under `output/ubuntu/benchmarks/aesni/`; optional `performance`/Windows rerun, no Windows AES-NI run |
| PDF/archive | not generated; identity fields filled; academic-integrity statement in `REPORT.md` Appendix A |

The main Ubuntu run uses CPU pinning, 4 threads and the time-based warm-up; cite
the 1 MiB point with its 16.2%/22.5% CV caveat. Ubuntu and Windows main
benchmarks use 30/100/30 runs; all points have N >= 30. The blueprint's nominal
1000/500/50 is optional. Windows main-benchmark `bench_environment.txt`
(2026-12-09) still has unresolved `!os_ver!`/`!cpu_name!`/`!active_plan!`
placeholders; the Windows `.bat` script now expands them on rerun (optional
clean rerun listed in `docs/missing/benchmarks.md`).
