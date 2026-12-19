# Lab 5 — `sigtool`: ECDSA-P256/P-384 and RSA-PSS-3072

Detached digital signatures with the required algorithms and parameters.

| Algorithm | Parameters | Status |
|---|---|---|
| ECDSA P-256 | NIST `prime256v1`, SHA-256, RFC 6979 deterministic nonce | required |
| ECDSA P-384 | NIST `secp384r1`, SHA-384, RFC 6979 deterministic nonce | +5 bonus |
| RSA-PSS | 3072-bit modulus, SHA-256, 32-byte random salt, MGF1-SHA256 | required |

The default signing path uses OpenSSL EVP. A second `--impl formula` path
implements the bonus arithmetic from primitives (elliptic-curve point
add/double/scalar-multiply, Fermat inversion, square-and-multiply RSA
exponentiation, PSS padding, and RFC 6979 HMAC-DRBG). It exists to show the
formulas, supports P-256 only, and is **not constant-time**.

Claimed score target: 100 required points, the **+15 formula-level bonus**,
and the separate **+5 P-384 bonus**.

## Dependencies

- C++17 compiler (GCC, Clang, MSVC, or MinGW)
- CMake >= 3.16
- OpenSSL >= 3.2 (tested with 4.0.2 and system 3.5.5). The deterministic ECDSA
  `nonce-type=1` parameter is the reason for the lower bound.
- Catch2 2.13.10, vendored as `tests/catch.hpp`
- Python 3.8+ only for benchmark summarising/plotting (`matplotlib` for plots)

Ubuntu: `sudo apt install -y build-essential cmake libssl-dev python3-matplotlib`.
The build uses the global OpenSSL; set `OPENSSL_ROOT_DIR` only for a custom
prefix.

## Build and test

```bash
cd lab05
scripts/build_linux.sh gcc          # or: scripts/build_linux.sh clang
```

This configures `build/ubuntu-<compiler>`, builds Release, and runs `ctest`.
By hand:

```bash
cmake -S . -B build/ubuntu-gcc -DCMAKE_BUILD_TYPE=Release
cmake --build build/ubuntu-gcc -j
(cd build/ubuntu-gcc && ctest --output-on-failure)
```

Windows (run from a developer prompt for MSVC, or with MinGW on `PATH`):

```bat
cd lab05
cmake -S . -B build\cmake-msvc -A x64
cmake --build build\cmake-msvc --config Release --parallel
ctest --test-dir build\cmake-msvc -C Release --output-on-failure
build\cmake-msvc\Release\sigtool.exe --kat kat\signature_vectors.json

rem Or with the helper script:
scripts\build_windows.bat msvc      rem or: gcc / clang
```

The CTest suite contains six tests: `ecdsa`, `rsapss`, `formula`, `negative`,
`kat`, and `cli`. The CLI test also cross-checks keys and signatures with the
`openssl` command when it is installed. Committed Ubuntu GCC evidence is in
`output/ubuntu/test_results/` (build, CTest, KAT, environment), including a
second CTest run against system OpenSSL 3.5.5. Windows MSVC, MinGW GCC, and
MinGW Clang CTest (`6/6`) and KAT (`4/4`) logs are in
`output/windows/test_results/`.

> **Linking & environment note:** `sigcore` is a small in-tree library built
> from this repo's sources, and `sigtool` links dynamically against OpenSSL
> (>= 3.2, global install preferred; falling back to static `.lib`/`.a` plus
> Windows system libraries when only static archives are installed). The Linux
> build script ignores an ambient `OPENSSL_ROOT_DIR` older than 3.2 and falls
> back to a course prefix (`$HOME/CryptoLib/lib/openssl/gcc`) only when the
> global one is missing or too old. On Windows set `OPENSSL_ROOT_DIR` (or pass
> `-DOPENSSL_ROOT_DIR=...` / vcpkg toolchain); `CMakeLists.txt` resolves
> `libs\openssl\<compiler>` bundles and prepends OpenSSL's and MinGW's `bin\`
> directories to `PATH` during `ctest`. Keep OpenSSL's `bin\` on `PATH` when
> invoking `sigtool.exe` directly against a DLL OpenSSL install.

## CLI

```
sigtool keygen --algo ecdsa-p256|ecdsa-p384|rsa-pss-3072 --pub FILE --priv FILE
                [--format pem|der]
sigtool sign   --algo ALGO --in FILE | --text STRING --priv KEY --out FILE
                [--hash sha256|sha384] [--encode der|raw|base64] [--impl evp|formula]
sigtool verify --algo ALGO --in FILE | --text STRING --sig FILE --pub KEY
                [--hash sha256|sha384] [--decode der|raw|base64] [--impl evp|formula]
sigtool verify --batch manifest.json [--impl evp|formula]
sigtool bench  [--runs N] [--runs-keygen N] [--ops N] [--warmup SECONDS] [--out CSV]
sigtool --kat FILE
sigtool help
```

Examples:

```bash
./build/ubuntu-gcc/sigtool keygen --algo ecdsa-p256 --pub ec.pub --priv ec.priv
./build/ubuntu-gcc/sigtool sign   --algo ecdsa-p256 --in msg.bin \
    --priv ec.priv --out msg.sig
./build/ubuntu-gcc/sigtool verify --algo ecdsa-p256 --in msg.bin \
    --sig msg.sig --pub ec.pub --verbose

./build/ubuntu-gcc/sigtool keygen --algo ecdsa-p384 --pub ec384.pub --priv ec384.priv
./build/ubuntu-gcc/sigtool sign   --algo ecdsa-p384 --in msg.bin \
    --priv ec384.priv --out msg384.sig
./build/ubuntu-gcc/sigtool verify --algo ecdsa-p384 --in msg.bin \
    --sig msg384.sig --pub ec384.pub

./build/ubuntu-gcc/sigtool keygen --algo rsa-pss-3072 --pub rsa.pub --priv rsa.priv
./build/ubuntu-gcc/sigtool sign   --algo rsa-pss-3072 --in msg.bin \
    --priv rsa.priv --out msg.pss --encode base64
./build/ubuntu-gcc/sigtool verify --algo rsa-pss-3072 --in msg.bin \
    --sig msg.pss --pub rsa.pub --decode base64
```

Signatures are detached: `--in` (or `--text`) is the message, `--sig` is the
separate signature file.

### Formats and defaults

| Item | Behaviour |
|---|---|
| Keys | PKCS#8 private / SubjectPublicKeyInfo public, PEM or DER |
| Keygen format | PEM by default; `--format der` writes DER |
| ECDSA signature | DER by default; `--encode raw` writes 64-byte (P-256) or 96-byte (P-384) `r‖s`; base64 also accepted |
| RSA-PSS signature | Raw 384-byte block by default; base64 accepted; DER rejected |
| Hash | SHA-256 for P-256/RSA-PSS, SHA-384 for P-384; a mismatched hash is rejected |
| Output | `--out` writes the selected encoding as bytes; without `--out`, stdout is hex unless base64 was selected |
| Implementation | `--impl evp` (default, OpenSSL) or `--impl formula` |

Key generation uses OpenSSL's default RSA public exponent, 65537. Loaded keys
are validated: EC keys must be P-256 or P-384, RSA keys must be exactly 3072
bits, and a private key is required for signing. A public key is never accepted
for signing. The `--hash` default follows the algorithm; an explicitly wrong
hash is rejected rather than silently substituted.

### Batch verification

`--batch` reads a JSON array (or an object with an `entries` array):

```json
{"entries": [
  {"id": "good", "algo": "ecdsa-p256", "in": "msg.bin", "sig": "msg.sig", "pub": "ec.pub"}
]}
```

Each entry may also set `hash` and `decode`. The command prints `PASS`/`FAIL`
per entry and exits non-zero if any entry fails.

### Known-answer tests

`kat/signature_vectors.json` contains four vectors:

1. RFC 6979 A.2.5 P-256/SHA-256, message `sample` — deterministic, compared
   byte-for-byte.
2. An independently generated OpenSSL P-256/SHA-256 signature — deterministic,
   compared byte-for-byte.
3. RFC 6979 A.2.6 P-384/SHA-384, message `sample` — deterministic, compared
   byte-for-byte.
4. An independently generated OpenSSL RSA-PSS-3072/SHA-256/salt-32 signature —
   verify-only, because PSS is randomised.

```bash
./build/ubuntu-gcc/sigtool --kat kat/signature_vectors.json
# KAT summary: 4 passed, 0 failed
```

## Design notes

- **Deterministic ECDSA.** The EVP path passes `OSSL_SIGNATURE_PARAM_NONCE_TYPE
  = 1` and sets the digest explicitly in `EVP_DigestSignInit_ex` (SHA-256 for
  P-256, SHA-384 for P-384), so OpenSSL derives `k` with RFC 6979 instead of its
  RNG. The formula path derives `k` with HMAC-SHA256 exactly as RFC 6979 §3.2
  specifies (P-256: one HMAC block is enough for `T`). Both produce the same
  signature for the same key and message.
- **Randomised PSS.** Every signature gets a fresh 32-byte salt from
  `RAND_bytes` (formula path) or OpenSSL (EVP path), so signing the same message
  twice yields different valid signatures.
- **Fail closed.** Malformed keys, wrong algorithms, wrong hashes and malformed
  signatures are rejected before output is written. A failed `verify` always
  prints the same `error: verification failed` line.
- **Encodings.** ECDSA signatures are converted between DER and fixed-width raw
  (32-byte components on P-256, 48 on P-384) with OpenSSL's `ECDSA_SIG` codec;
  RSA-PSS remains the raw RSA block.

## Security discussion

### Deterministic vs random ECDSA nonces

With random nonces, a weak or repeated RNG can leak the private key. RFC 6979
replaces the RNG at signing time with HMAC-DRBG seeded by the private key and
the message hash. The trade-off is that signatures are reproducible, which may
matter in privacy-sensitive protocols, and a fault in the DRBG affects every
signature deterministically. Key generation still needs a secure RNG. This tool
uses OpenSSL's DRBG for keys and for the PSS salt.

### Nonce reuse

For two signatures over messages with hashes `e1, e2` using the same nonce `k`:

`s1 = k⁻¹(e1 + r·d)`, `s2 = k⁻¹(e2 + r·d)` (mod `n`).

Subtracting gives `k = (e1 - e2)/(s1 - s2)` and then
`d = (s1·k - e1)/r`. The private key is recovered from public data. RFC 6979
prevents accidental reuse for the same key and message; it does not make a
broken RNG in key generation safe.

### RSA-PSS vs PKCS#1 v1.5

PSS is randomised and has a security proof in the random-oracle model with a
tight reduction to RSA inversion. PKCS#1 v1.5 uses a fixed encoding; it is still
widely deployed, but lax verification and cross-protocol attacks have caused
forgeries, and it has no comparable tight proof. PSS also makes the encoded
message depend on a fresh salt, so signatures are not reusable across contexts
and precomputation against a fixed encoding is less useful.

### Role of the salt

The 32-byte salt makes `H' = SHA-256(0x00…00 ‖ SHA-256(M) ‖ salt)` unique per
signature. It hides the message hash inside the PSS encoding and prevents an
attacker from precomputing a valid encoded block for a chosen message. Salt
length 32 equals the hash length, as required by the brief and recommended by
RFC 8017. The salt is not a secret and is carried inside the signature.

### Sizes and cost

| Scheme | Signature size | Key/signing cost (typical) |
|---|---|---|
| ECDSA P-256 | 64 bytes raw, about 70–72 bytes DER | small keys; scalar multiplication for sign and verify |
| ECDSA P-384 | 96 bytes raw, about 102–104 bytes DER | small keys; slower scalar multiplication than P-256 |
| RSA-PSS-3072 | 384 bytes | large keys; private exponentiation for sign, public exponent 65537 for verify |

ECDSA has much smaller signatures and keys. RSA-PSS verification is usually
cheap because the public exponent is small, while RSA signing is comparatively
expensive. For large messages the hash dominates both schemes; the signature
operation cost is roughly constant per message.

### Constant time, error leakage and side channels

Signing and key generation handle secrets and must avoid secret-dependent
branches, memory access and timing. The EVP path delegates this to OpenSSL,
which uses constant-time field arithmetic and RSA blinding. Verification
processes only public inputs, so constant-time behaviour is not required to
protect a secret, but parsing and error handling should stay uniform.

This tool deliberately reports a generic verification error and does not reveal
which check failed. It is an offline CLI; it does not defend against an attacker
who can measure local timing or inject faults. The formula path branches on
exponent bits, uses Fermat inversion, and has no blinding, so it leaks timing
and is unsuitable for production secrets. Fault injection against RSA
exponentiation (for example, a faulty CRT result) can reveal the key; the EVP
path relies on OpenSSL's mitigations, and this tool does not add a sign-then-
verify fault check.

### Comparison with Lab 6

Lab 6 uses ML-DSA (signatures) and ML-KEM (key encapsulation). ML-DSA
signatures and public keys are kilobytes rather than tens or hundreds of bytes,
and ML-KEM is a KEM, not a signature scheme. The classical schemes here are
smaller and usually faster, but they are not post-quantum secure. A migration
would combine the two rather than replace one with the other: hybrid
certificates/TLS carry both a classical signature and a PQ signature during the
transition. Any concrete Lab 6 timings must come from the Lab 6 tool; no
numbers are claimed here.

## Limitations

- SHA-384 is accepted only with P-384, and SHA-256 only with P-256/RSA-PSS;
  the CLI rejects a mismatched hash rather than silently substituting one.
- The formula path supports P-256 only and is not constant-time; P-384 uses
  OpenSSL EVP.
- Benchmarks are single-threaded and cover the required message sizes only;
  see `BENCHMARKS.md`. Ubuntu (2026-12-17, 810 rows) and Windows (2026-12-19,
  810 rows, MSVC) both satisfy 30 x 1000 ops through 8 MiB; Windows P-256
  1/8 MiB show throttling noise (CV 77.6% / 14.9%). The 17/12 Ubuntu env log
  lacks `governor:` and the 19/12 Windows env log lacks timestamp/OS/CPU/power
  metadata; scripts now write them on rerun (`docs/missing/benchmarks.md`).
- Peak RSS measured separately on Ubuntu GCC: 17,844 KiB
  (`output/ubuntu/benchmarks/peak_rss_gcc.txt`).
- Windows MSVC, MinGW GCC, and MinGW Clang build/CTest/KAT logs are saved under
  `output/windows/test_results/`; benchmark evidence is committed for both
  Ubuntu (2026-12-17, 810 rows) and Windows (2026-12-19, 810 rows, CPU 0).
- A separate `REPORT.md` is included and covers the security discussion and full
  performance analysis; this README is the shorter guide.

## Self-grade checklist

| Criterion | Points | Evidence / status |
|---|---:|---|
| Correct ECDSA sign/verify | 20 | RFC 6979 P-256/P-384 KAT, EVP/formula parity, `ecdsa` tests |
| Correct RSA-PSS sign/verify | 20 | salt-32 randomness test, KAT verify, `rsapss` tests |
| Robust key handling and formats | 15 | PEM/DER, DER/raw/base64 signatures, algorithm validation |
| Negative tests and UX | 10 | `negative` suite and `cli` test fail closed |
| Performance study and analysis | 20 | scripts and method in `BENCHMARKS.md`; 30 x 1000 ops through 8 MiB complete on Ubuntu and Windows (Windows P-256 1/8 MiB noisy) |
| Cross-platform build and documentation | 5 | Ubuntu and Windows (MSVC, MinGW GCC, MinGW Clang) built and tested |
| Report quality | 10 | `REPORT.md` covers 11 sections, security discussion and Peak RSS (17,844 KiB) |
| Bonus: formula-level implementation | +15 | `--impl formula` and `formula` test suite |
| Bonus: ECDSA P-384/SHA-384 | +5 | keygen/sign/verify, RFC 6979 A.2.6 KAT, raw/DER tests |

## Academic integrity

The implementation, tests and documentation are the author's own work. OpenSSL
is used as the cryptographic provider and as an independent encoding/signature
cross-check. RFC 6979 and RFC 8017 define the nonce and PSS algorithms; the
test vectors are cited in `kat/signature_vectors.json`. AI tooling was used to
assist drafting and review; all build and test results in this repository were
produced locally.
