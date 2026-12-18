# NT219 - Cryptography Labs

Course laboratory work for NT219. Each lab is self-contained and builds with
CMake. Lab 1 uses Crypto++ for its primitives; Lab 2 implements AES/CTR in pure
C++ and uses OpenSSL only as a test oracle; Labs 3-6 use OpenSSL.

## Layout

```
NT219/
  README.md           this file
  docs/               course briefs, blueprint and audit notes
  lab01/              Lab 1 - symmetric encryption CLI (aestool)
  lab02/              Lab 2 - pure C++ AES/CTR
  lab03/              Lab 3 - RSA-OAEP + hybrid AES-GCM (rsatool)
  lab04/              Lab 4 - hashing, X.509, MD5/length-extension demos (hashtool)
  lab05/              Lab 5 - ECDSA-P256/P-384 + RSA-PSS-3072 signatures (sigtool)
  lab06/              Lab 6 - ML-DSA/ML-KEM and PQ certificates (pqtool)
```

### lab01

```
CMakeLists.txt        build (MSVC, MinGW GCC/Clang, Linux GCC/Clang)
src/                  aescore (modes + container), C ABI and CLI
tests/                unit tests (Catch2, vendored) and CLI test
kat/                  NIST/RFC known-answer vectors
gui/                  Tkinter GUI calling the shared library
scripts/              build, benchmark, summarise and plot scripts
output/               benchmark evidence and generated charts
README.md             CLI, container format and security design
BENCHMARKS.md         full benchmark matrix and cross-platform charts
REPORT.md             Vietnamese lab report (current)
```

### docs

```
lab1.txt                    official Lab 1 brief, constraints and rubric
Lab2.txt ... Lab6.txt       Lab 2-6 briefs
lab requirement.md          course/toolchain core
GradingSystem.txt           performance, report and submission rules
blueprint/                  architecture blueprint and per-lab briefs
missing/                    implementation audit for Labs 1-3
memory/                     repo memory (Index, architecture, decisions, history)
```

Use `lab01/README.md` and `lab01/BENCHMARKS.md` for the current build and output
layout.

## Dependencies (Ubuntu)

```bash
sudo apt install -y build-essential cmake python3 python3-matplotlib \
    libcryptopp-dev libssl-dev
```

Each lab's `README.md` lists what it needs and the OpenSSL minimum. The build
scripts use the global libraries and only fall back to a private prefix when it
is too old: Lab 3 needs OpenSSL >= 4.0, Lab 4 >= 3.0, Lab 5 >= 3.2, Lab 6 >= 3.5
(for Lab 3, if the distro package is older than 4.0, install a 4.0.x build or
set `OPENSSL_ROOT_DIR` to an existing one). On Windows install Crypto++/OpenSSL
with vcpkg (or the course bundle) and set `CRYPTOPP_ROOT` / `OPENSSL_ROOT_DIR`
to that prefix.

## Build and test (Ubuntu)

Via the script (configures `build/ubuntu-gcc`, builds and runs CTest), or with
plain CMake in `build/cmake-gcc`. All paths are in-repo; nothing goes to `/tmp`.

```bash
cd NT219   # repo root

# Lab 01
(cd lab01 && scripts/build_linux.sh gcc)
cmake -S lab01 -B lab01/build/cmake-gcc -DCMAKE_BUILD_TYPE=Release
cmake --build lab01/build/cmake-gcc -j"$(nproc)"
(cd lab01/build/cmake-gcc && ctest --output-on-failure)
./lab01/build/cmake-gcc/aestool --kat lab01/kat/vectors.json

# Lab 02
(cd lab02 && scripts/build_linux.sh gcc)
cmake -S lab02 -B lab02/build/cmake-gcc -DCMAKE_BUILD_TYPE=Release
cmake --build lab02/build/cmake-gcc -j"$(nproc)"
(cd lab02/build/cmake-gcc && ctest --output-on-failure)
./lab02/build/cmake-gcc/aestool --kat lab02/kat/vectors.json

# Lab 03 (needs OpenSSL >= 4.0; drop -DOPENSSL_ROOT_DIR once it is global)
(cd lab03 && scripts/build_linux.sh gcc)
cmake -S lab03 -B lab03/build/cmake-gcc -DCMAKE_BUILD_TYPE=Release \
      -DOPENSSL_ROOT_DIR="$HOME/CryptoLib/lib/openssl/gcc"
cmake --build lab03/build/cmake-gcc -j"$(nproc)"
(cd lab03/build/cmake-gcc && ctest --output-on-failure)
./lab03/build/cmake-gcc/rsatool --kat lab03/kat/oaep_vectors.json

# Lab 04
(cd lab04 && scripts/build_linux.sh gcc)
cmake -S lab04 -B lab04/build/cmake-gcc -DCMAKE_BUILD_TYPE=Release
cmake --build lab04/build/cmake-gcc -j"$(nproc)"
(cd lab04/build/cmake-gcc && ctest --output-on-failure)
./lab04/build/cmake-gcc/hashtool --kat lab04/kat/hash_vectors.json

# Lab 05
(cd lab05 && scripts/build_linux.sh gcc)
cmake -S lab05 -B lab05/build/cmake-gcc -DCMAKE_BUILD_TYPE=Release
cmake --build lab05/build/cmake-gcc -j"$(nproc)"
(cd lab05/build/cmake-gcc && ctest --output-on-failure)
./lab05/build/cmake-gcc/sigtool --kat lab05/kat/signature_vectors.json

# Lab 06
(cd lab06 && scripts/build_linux.sh gcc)
cmake -S lab06 -B lab06/build/cmake-gcc -DCMAKE_BUILD_TYPE=Release
cmake --build lab06/build/cmake-gcc -j"$(nproc)"
(cd lab06/build/cmake-gcc && ctest --output-on-failure)
./lab06/build/cmake-gcc/pqtool --kat lab06/kat/pq_vectors.json
```

Run the commands from the repo root; the KAT paths are relative to it. Use a
separate build directory per lab so the script build (`build/ubuntu-gcc`) and
the plain CMake build (`build/cmake-gcc`) do not share a cache.

## Quick start (Lab 1)

Windows, from a "x64 Native Tools Command Prompt for VS 2026":

```bat
cd /d E:\NT219\lab01
scripts\build_windows.bat msvc
scripts\bench_windows_controlled.bat
```

Use `scripts\run_benchmarks.bat msvc` only for a quick, less-controlled run.

Linux:

```bash
cd lab01
scripts/build_linux.sh gcc
scripts/run_benchmarks.sh gcc
```

Graphs:

```bat
cd lab01
python scripts\plot_crossplatform.py
```

GUI (bonus, shared library):

```bat
cd lab01
gui\build_gui.bat
gui\run_gui.bat
```

Linux: `./gui/build_gui.sh` then `./gui/run_gui.sh` after
`sudo apt install python3-tk libcryptopp-dev`.

The build, KAT (29/29 on Windows), `ctest` and benchmark matrix are verified
with MSVC 19.51 x64 on Windows (logs in `lab01/output/windows/test_results/` and
`lab01/output/windows/neg_results/`). MinGW GCC 16.2.0 and MinGW Clang 22.1.8
also build and pass the 29-vector KAT and `ctest` 2/2. Ubuntu GCC 15.2 and
Clang 21.1.8 also pass 29/29 and `ctest` 2/2 (logs refreshed 2026-11-05). The Tkinter GUI
bonus is built against the shared library and passes its eight-mode self-test on
Windows and
Linux. The Ubuntu benchmark data is the 48-row GCC 15.2 matrix from
`lab01/output/ubuntu/benchmarks/`; Ubuntu Clang was built and tested but not
benchmarked. The Windows benchmark matrix is the controlled 25/10 run, and
`summary_robust.csv` records its remaining noisy configurations. See
`lab01/README.md` for the CLI, `lab01/BENCHMARKS.md` for the benchmark method and
the completed Vietnamese report in `lab01/REPORT.md` for results, statistics and
analysis. The report is current for the committed Windows run.

## Quick start (Lab 2)

Windows, from a "x64 Native Tools Command Prompt for VS 2026":

```bat
cd /d E:\NT219\lab02
scripts\build_windows.bat msvc
cd build\windows-msvc
ctest -C Release --output-on-failure
cd ..\..
scripts\run_benchmarks.bat msvc
```

Linux:

```bash
cd lab02
scripts/build_linux.sh gcc
THREADS=4 PIN_CPU=0-3 scripts/run_benchmarks.sh gcc
```

Lab 2 implements AES-128/192/256 and CTR in pure C++17; OpenSSL is linked only
into `test_crossval` and `bench_openssl`. The current KAT has 9 vectors and
CTest has 4 tests. Windows MSVC 19.51, MinGW GCC 16.2.0 and MinGW Clang 22.1.8
each passed 9/9 KAT and 4/4 CTest before the oracle switch; the CTest/
cross-validation logs still need a rerun with OpenSSL. The Windows MSVC
benchmark and OpenSSL throughput were rerun on 2026-11-10 at the chosen
1000/100/30 rows with summary, seven plots and an updated audit under
`lab02/output/windows/benchmarks/`. Ubuntu GCC 15.2 logs show 9/9 KAT, 4/4
CTest with OpenSSL, and a 30/100/30 benchmark (2026-12-09); OpenSSL throughput
comparison (2026-12-12) is in `lab02/output/ubuntu/benchmarks/openssl/`; see
`docs/missing/lab2.md`. The Vietnamese report is `lab02/REPORT.md`; benchmark
details are in `lab02/BENCHMARKS.md`. PDF/archive are still missing.

## Quick start (Lab 3)

Linux:

```bash
cd lab03
# needs OpenSSL 4.0.x or newer (system, or point OPENSSL_ROOT_DIR at a 4.0 prefix)
scripts/build_linux.sh gcc
./build/ubuntu-gcc/rsatool keygen --bits 3072 --pub pub.pem --priv priv.pem
./build/ubuntu-gcc/rsatool encrypt --in msg.bin --pub pub.pem --out ct.bin --label ctx
./build/ubuntu-gcc/rsatool decrypt --in ct.bin --priv priv.pem --out msg.bin --label ctx
./build/ubuntu-gcc/rsatool --kat kat/oaep_vectors.json
(cd build/ubuntu-gcc && ctest --output-on-failure)
```

Windows:

```bat
cd lab03
scripts\build_windows.bat msvc
```

Lab 3 uses OpenSSL 4.0.x (4.0.2 in the committed run) for RSA-OAEP-SHA256 and AES-256-GCM. It writes PEM,
DER and metadata for 3072/4096-bit keys, switches to a versioned hybrid envelope
above the direct OAEP limit, and fails closed on tampered ciphertext, tags,
headers, labels, keys and encodings. See `lab03/README.md` for the format and
`lab03/REPORT.md` / `lab03/BENCHMARKS.md` for the report and measured results.
Ubuntu GCC 15.2 + OpenSSL 4.0.2: KAT 2/2, `ctest` 5/5, CPU-pinned 4-thread
benchmark (1000/100 runs) with summary and three plots under
`lab03/output/ubuntu/benchmarks/`. Windows MSVC 2026-11-10 and MinGW GCC
2026-11-09 pass KAT 2/2 and `ctest` 5/5; the MSVC benchmark is under
`lab03/output/windows/benchmarks/`. Manual OAEP and AES-CTR+HMAC tests are
implemented; PDF/archive are still missing.

## Quick start (Lab 4)

Linux:

```bash
cd lab04
scripts/build_linux.sh gcc
./build/ubuntu-gcc/hashtool --algo sha256 --text abc
./build/ubuntu-gcc/hashtool --algo shake256 --outlen 64 --text abc
./build/ubuntu-gcc/hashtool --kat kat/hash_vectors.json
(cd build/ubuntu-gcc && ctest --output-on-failure)
```

Lab 4 supports SHA-2, SHA-3 and SHAKE, streamed file hashing, X.509 field
extraction with one-link signature verification, and offline MD5 collision and
SHA-256 length-extension demos. Ubuntu GCC 15.2 + OpenSSL 4.0.2: KAT 31/31 and
`ctest` 5/5; Clang 21.1.8 also passes. Windows/MSVC KAT and `ctest` evidence
plus benchmark CSVs and plots are under `lab04/output/windows/`; see
`lab04/BENCHMARKS.md` for the cross-platform comparison and missing Windows
run-time metadata. Ubuntu benchmark data and plots are under
`lab04/output/ubuntu/benchmarks/`. TLS deployment evidence is committed; the
bonus chosen-prefix demo is an honest identical-prefix fallback. See
`lab04/README.md`, `lab04/BENCHMARKS.md` and `lab04/REPORT.md`.

## Quick start (Lab 5)

Linux:

```bash
cd lab05
scripts/build_linux.sh gcc
./build/ubuntu-gcc/sigtool --kat kat/signature_vectors.json
(cd build/ubuntu-gcc && ctest --output-on-failure)
```

Lab 5 uses OpenSSL EVP (>= 3.2) for ECDSA-P256/SHA-256 and P-384/SHA-384 with
RFC 6979 deterministic nonces, plus RSA-PSS-3072/SHA-256 with a 32-byte random
salt. Keys are PEM/DER; ECDSA signatures default to DER and RSA-PSS to the raw
384-byte block. A non-default `--impl formula` path implements the arithmetic
for the +15 bonus but is P-256-only and deliberately not constant-time. Ubuntu
GCC 15.2 + OpenSSL 4.0.2 (and system 3.5.5): KAT 4/4, `ctest` 6/6, evidence
under `lab05/output/ubuntu/test_results/`. Benchmarks are scripted but not run;
Windows is not verified. The +15 formula bonus and the separate +5 P-384 bonus
are claimed. See `lab05/README.md` and `lab05/BENCHMARKS.md`.

## Quick start (Lab 6)

Linux:

```bash
cd lab06
scripts/build_linux.sh gcc
./build/ubuntu-gcc/pqtool --kat kat/pq_vectors.json
(cd build/ubuntu-gcc && ctest --output-on-failure)
```

Lab 6 uses OpenSSL >= 3.5 (4.0.2 used here) for ML-DSA-44/65/87 and
ML-KEM-512/768/1024, a JSON PQ certificate signed over a documented canonical
encoding, negative tests, batch operations and benchmarks. Ubuntu GCC 15.2 +
OpenSSL 4.0.2: KAT 2/2, `ctest` 6/6, evidence under
`lab06/output/ubuntu/`. Windows scripts are included but not verified here.
See `lab06/README.md` and `lab06/BENCHMARKS.md`.
