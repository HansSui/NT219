# Lab 6 — Post-Quantum Signatures and Certificates

`pqtool` is a C++17/OpenSSL CLI for ML-DSA (FIPS 204) and ML-KEM (FIPS 203),
plus a minimal ML-DSA-signed certificate. The default path uses OpenSSL's
vetted provider implementations; an optional `--impl formula` path implements
FIPS 203 ML-KEM-512/768/1024 from primitives (+15 bonus).

> **Status:** implemented and verified on Ubuntu (GCC 15.2 +
> OpenSSL 4.0.2, Clang 21.1.8, ASan+UBSan; CTest `7/7`, KAT `2/2`) and Windows
> (MSVC 19.51, MinGW GCC 16.2, MinGW Clang 22.1 + OpenSSL 4.0.3; CTest `6/6`
> from pre-bonus run, KAT `2/2`). Benchmarks exist for Ubuntu (2026-12-17) and
> Windows MSVC (2026-12-19), 720 rows each (the 19/12 Windows run lacks
> `bench_environment.txt`; script fixed). Bonus evidence lives in
> `output/ubuntu/bonus/`.

---

## Dependencies

| Dependency | Version | Notes |
|---|---|---|
| C++ | C++17 | GCC 15.2 used for the evidence |
| CMake | ≥ 3.16 | out-of-source build |
| OpenSSL | ≥ 3.5 | ML-DSA/ML-KEM provider support; 4.0.2 used |
| Catch2 | 2.13.10 | vendored `tests/catch.hpp` |
| Python | 3.8+ | optional statistics and plots |

OpenSSL is the PQC implementation: ML-DSA-44/65/87 and ML-KEM-512/768/1024
are fetched by name from the default provider. The CLI never uses `rand()` or
`std::random`; key generation and encapsulation use OpenSSL's DRBG.

Ubuntu: `sudo apt install -y build-essential cmake libssl-dev python3-matplotlib`.
The build uses the global OpenSSL (>= 3.5; 4.0.2 used); set `OPENSSL_ROOT_DIR`
only for a custom prefix.

## Build and test

```bash
cd lab06
scripts/build_linux.sh gcc           # or: scripts/build_linux.sh clang
./build/ubuntu-gcc/pqtool --kat kat/pq_vectors.json
(cd build/ubuntu-gcc && ctest --output-on-failure)
```

Current counts: KAT `2/2` (ML-KEM vector also cross-checks `--impl formula`),
CTest `7/7` on Ubuntu (`mldsa`, `mlkem`, `pqcert`, `formula`, `negative`,
`kat`, `cli`). Windows last passed CTest `6/6` prior to adding `formula`.
Windows (from an x64 Native Tools prompt for MSVC, or with MinGW on `PATH`):

```bat
cd lab06
cmake -S . -B build\cmake-msvc -A x64
cmake --build build\cmake-msvc --config Release --parallel
ctest --test-dir build\cmake-msvc -C Release --output-on-failure
build\cmake-msvc\Release\pqtool.exe --kat kat\pq_vectors.json

rem Or with the helper script:
scripts\build_windows.bat msvc      rem or: gcc / clang
```

> **Linking & environment note:** `pqcore` is built from this repo's sources,
> and `pqtool` links dynamically against OpenSSL (>= 3.5, global install
> preferred; falling back to static `.lib`/`.a` plus Windows system libraries
> when only static archives are installed). The Linux script falls back to the
> course prefix (`$HOME/CryptoLib/lib/openssl/gcc`) only when the global OpenSSL
> is older than 3.5, and ignores an ambient `OPENSSL_ROOT_DIR` that is too old.
> On Windows set `OPENSSL_ROOT_DIR=/path/to/prefix` (or pass
> `-DOPENSSL_ROOT_DIR=...` / vcpkg toolchain); `CMakeLists.txt` resolves
> `libs\openssl\<compiler>` bundles and prepends OpenSSL's and MinGW's `bin\`
> directories to `PATH` during `ctest`. Keep OpenSSL's `bin\` on `PATH` when
> running `pqtool.exe` directly against a DLL OpenSSL install.

## CLI

```bash
pqtool keygen --algo mldsa-44 --pub pub.pem --priv priv.pem
pqtool sign   --algo mldsa-44 --in msg.bin --priv priv.pem --out sig.bin
pqtool verify --algo mldsa-44 --in msg.bin --sig sig.bin --pub pub.pem

pqtool keygen --algo mlkem-512 --pub kem.pub --priv kem.priv [--impl evp|formula]
pqtool encaps --algo mlkem-512 --pub kem.pub --ct ct.bin --ss ss.bin [--impl evp|formula]
pqtool decaps --algo mlkem-512 --priv kem.priv --ct ct.bin --ss ss.bin [--impl evp|formula]
cmp ss.bin ss.bin   # decapsulated secret must equal the sender's secret

pqtool timing --algo mlkem-512 [--impl evp|formula] [--runs 30] [--ops 1000] [--out CSV]
```

Algorithms: `mldsa-44`, `mldsa-65`, `mldsa-87`, `mlkem-512`, `mlkem-768`,
`mlkem-1024`. `keygen --format der` selects DER. Inputs may be a file (`--in`)
or a literal (`--text`); signatures are raw by default and can be base64 with
`--encode base64` / `--decode base64`.

### PQ certificate

```bash
pqtool keygen --algo mldsa-44 --pub ca.pub --priv ca.priv
pqtool keygen --algo mldsa-44 --pub subject.pub --priv subject.priv
pqtool cert sign   --algo mldsa-44 --ca-priv ca.priv --subject Alice \
                   --subject-pub subject.pub --issuer PQ-CA --out cert.json
pqtool cert verify --algo mldsa-44 --ca-pub ca.pub --cert cert.json
```

`cert.json` contains `subject`, `public_key` (base64 DER SubjectPublicKeyInfo),
`issuer` and `signature` (base64 ML-DSA signature). The signature covers a
canonical, newline-delimited, length-prefixed encoding of the signed fields:

```
NT219-PQCERT-V1\n
<len(subject)>:<subject>\n
<len(public_key DER)>:<public_key DER>\n
<len(issuer)>:<issuer>\n
```

The signature itself is excluded. Changing any signed field makes
`cert verify` fail. The CA key algorithm is selected with `--algo`; the
subject may be any key `pqtool` can encode.

### Batch operations

`batch verify` and `batch decaps` take a list file. Each non-empty,
non-`#` line is two TAB-separated paths:

```
# verify: message<TAB>signature
msg1.bin	sig1.bin
msg2.bin	sig2.bin
```

```bash
pqtool batch verify --algo mldsa-44 --pub pub.pem --in verify.list
pqtool batch decaps --algo mlkem-512 --priv kem.priv --in decaps.list
```

Both print `passed/total` and exit non-zero if any item fails.

## Formats and key validation

- **Keys:** PEM `PUBLIC KEY` (SPKI) and `PRIVATE KEY` (PKCS#8), or the same
  DER structures. This is OpenSSL's defined encoding for ML-DSA/ML-KEM keys,
  not a custom armor.
- **Signatures:** raw bytes (2420/3309/4627 bytes) or base64.
- **KEM ciphertexts:** raw bytes (768/1088/1568 bytes).
- Every key is checked with `EVP_PKEY_is_a` against the requested algorithm
  before use; a private key is required for signing/decapsulation.
- Fail-closed: malformed keys, wrong algorithm, truncated ciphertexts and
  signature failures exit non-zero. Output files are written only after a
  successful operation.

## Known-answer tests

`kat/pq_vectors.json` stores deterministic FIPS 204/203 regression vectors:
a 32/64-byte keygen seed plus a message or encapsulation entropy value. The
KAT runner regenerates the key, signs deterministically (ML-DSA) or
encapsulates deterministically (ML-KEM), and compares the exact bytes.

> `shortcut: the two committed KAT vectors were produced by OpenSSL 4.0.2, not copied from NIST ACVP; upgrade by adding the ACVP ML-DSA/ML-KEM prompt/expected files when offline storage is available.`

Round-trip and negative tests cover modified messages, signatures, public
keys, ciphertexts, wrong private keys, malformed encodings and tampered
certificates.

## Benchmarks

`scripts/run_benchmarks.sh` uses this matrix:

| Size | Runs | Ops per run |
|---|---:|---:|
| 1 KiB | 30 | 1000 |
| 16 KiB | 30 | 1000 |
| 1 MiB | 30 | 1000 |
| 8 MiB | 30 | 1000 |

The tool applies `--ops` to sizes ≤ 8 MiB and one op above 8 MiB. Key generation uses 30
independent keys. ML-KEM keygen/encaps/decaps are size-independent and are
recorded with `size_bytes=0`. Default algorithms are `mldsa-44`, `mldsa-65`,
`mlkem-512`, `mlkem-768`; override with `ALGOS=...`.

```bash
scripts/run_benchmarks.sh gcc
python3 scripts/summarize_bench.py --dir output/ubuntu/benchmarks
python3 scripts/plot_bench.py --dir output/ubuntu/benchmarks \
  --out-dir output/ubuntu/benchmarks/graphs --platform ubuntu-gcc
```

Results and interpretation are in [BENCHMARKS.md](BENCHMARKS.md). Committed
evidence is 720 rows per platform: Ubuntu GCC (2026-12-17) and Windows MSVC
(2026-12-19). The 19/12 Windows run has no `bench_environment.txt`; the `.bat`
script now writes it on rerun. Cross-OS comparison is observational (different
hosts/compilers); Peak RSS on Ubuntu was measured separately at 17,500 KiB
(`mldsa-44`) / 9,476 KiB (`mlkem-768`) in
`output/ubuntu/benchmarks/peak_rss_gcc.txt`.

## Bonus (+15): Formula-level ML-KEM (FIPS 203)

`src/mlkem_formula.{hpp,cpp}` implements ML-KEM-512, ML-KEM-768 and ML-KEM-1024
from lattice primitives behind `--impl formula` (default remains `evp`):

- **Lattice math:** NTT/inverse NTT (FIPS 203 Alg. 9/10), negacyclic
  `multiplyNtts`, Barrett reduction (`barrettReduce`, exhaustively tested for
  all `a < 2^24`), `SampleNTT` rejection sampling over `EVP_DigestSqueeze`
  (SHAKE128), CBD sampling, branch-free `Compress_d` / `Decompress_d`,
  `ByteEncode_d` / `ByteDecode_d`, and the Fujisaki–Okamoto transform.
- **Constant-time design:** no secret-dependent branches in NTT, CBD,
  compress/decompress, or decode; `decapsulate` uses an OR-accumulated
  comparison and branch-free mask select between `K'` and `J(z || c)`;
  temporary secrets are wiped with `OPENSSL_cleanse`. Only `SampleNTT` branches,
  and solely on public matrix seed `rho`.
- **Cross-validation:** byte-for-byte parity with OpenSSL EVP across all three
  parameter sets for deterministic keygen (`seed = d || z`), encaps (`ikme = m`),
  and implicit rejection (`test_formula`: 93 assertions / 6 cases, plus `kat`
  and `cli`). `--impl formula` rejects ML-DSA commands fail-closed.
- **Timing check (supporting evidence, not double-counted):** `pqtool timing`
  runs interleaved valid-vs-tampered decapsulation timings (30 × 1000 ops) and
  reports Welch's `t` (dudect convention `|t| < 4.5`). Run `scripts/run_bonus.sh
  gcc` to regenerate `output/ubuntu/bonus/`.

## Security discussion

- **Signature size vs security:** ML-DSA signatures are 2.4–4.6 KiB versus
  ~64 bytes for ECDSA P-256. ML-DSA-44 targets NIST level 2 (~128-bit),
  ML-DSA-65 level 3, ML-DSA-87 level 5.
- **Deterministic signing:** FIPS 204 derives the per-message randomness from
  the private key and message (or hedges with fresh randomness). The KAT path
  uses the deterministic option, avoiding the ECDSA nonce-reuse failure mode.
- **Rejection sampling:** ML-DSA retries when the sampled signature would leak
  information; the failure probability is negligible but part of the algorithm.
- **ML-KEM IND-CCA:** ML-KEM is a KEM, not a signature scheme. The
  Fujisaki–Okamoto transform hashes the shared secret with the ciphertext.
  Decapsulation of an altered ciphertext uses **implicit rejection**: it
  returns a pseudorandom fallback secret rather than an error, so callers must
  compare secrets and authenticate the transcript.
- **Ciphertext size:** ML-KEM-512 ciphertexts are 768 bytes versus 256 bytes
  for an RSA-2048 ciphertext and ~32 bytes for an ephemeral ECDH share.
- **Why not ML-KEM for signing:** a KEM only establishes a shared secret. A
  signature needs a private-key-authenticated message; ML-DSA provides it.
- **Hybrid migration:** combine X25519/ECDSA with ML-KEM/ML-DSA (as in
  X25519MLKEM768) so a break in either family does not break the session.
- **Side channels:** table/lattice implementations must avoid secret-dependent
  branches and memory access. OpenSSL's provider path remains the default
  production choice; `--impl formula` is a portable reference implementation
  built constant-time by construction for the +15 bonus (see section above).

## Limitations

- Windows builds, CTest (`6/6`), and KAT (`2/2`) pass for MSVC, MinGW GCC,
  and MinGW Clang (`output/windows/test_results/`), predating the
  `--impl formula` bonus (`test_formula` has not yet been rerun on Windows).
  Windows MSVC benchmarks (720 rows, 2026-12-19) pass the matrix but lack that
  run's `bench_environment.txt`; the `.bat` script now records it on rerun.
- `mlkem_formula` is portable scalar C++ (not AVX2/vectorised); it is
  constant-time by construction but has not been verified with `dudect` or
  `valgrind`/ctgrind tooling.
- The benchmark numbers are CPU-, compiler- and OpenSSL-build-specific;
  Windows-vs-Ubuntu comparison is observational across different hosts.
- The certificate is a teaching format (JSON + length-prefixed signing
  input), not X.509 and not a replacement for a real PKI.
- No AES/hybrid envelope is implemented here; Lab 3 covers hybrid encryption.
- The KAT vectors are deterministic regressions, not an independent
  implementation of FIPS 204/203.
