# Lab 3 — RSA-OAEP and hybrid encryption (`rsatool`)

Implements RSA-OAEP with SHA-256/MGF1-SHA-256, optional OAEP labels, and an
automatic AES-256-GCM hybrid envelope for messages above the RSA plaintext
limit. Keys are written as PEM, DER and a metadata JSON file.

**Library decision:** this lab uses **OpenSSL 4.0.x or newer** for all primitives
and key formats. Ubuntu evidence used 4.0.2; the Windows benchmark used the
host 4.0.x install (build scripts target 4.0.3), but has no version log. OpenSSL
CLI 4.0.2 was used only as an independent cross-check; it is never called by
`rsatool` at runtime. Rejected alternative: Crypto++ 8.9.0, because the
installed package has no PEM helpers and would force hand-written PEM/ASN.1
plumbing. See `docs/memory/decisions.md`.

## Dependencies

| Dependency | Version used | Notes |
|---|---|---|
| CMake | ≥ 3.16 (tested 4.2.3) | same as Labs 1–2 |
| C++ compiler | C++17 (GCC 15.2, Clang 21.1.8, MSVC 19.51, MinGW GCC 16.2) | |
| OpenSSL | **4.0.x or newer (4.0.2+)** | `OPENSSL_ROOT_DIR` / `D:\cryptolibrary` |
| Catch2 | 2.13.10 | vendored at `tests/catch.hpp` |
| Python | 3.8+ | benchmark summary/plots (`matplotlib` for plots) |

Ubuntu:

```bash
sudo apt install -y build-essential cmake python3-matplotlib libssl-dev
```

Lab 3 needs OpenSSL **4.0.x or newer**. If the distro `libssl-dev` is older,
install an OpenSSL 4.0.x build or point the build at an existing prefix:
`OPENSSL_ROOT_DIR="..." scripts/build_linux.sh gcc`.
The build script otherwise uses the global OpenSSL and falls back to such a
prefix automatically only when the global one is too old.

Windows (MSVC): install "Desktop development with C++" and OpenSSL **4.0.x or
newer**, then set `OPENSSL_ROOT_DIR` to that prefix. MinGW: install MinGW
OpenSSL 4.0.x or newer and pass its prefix the same way.

## Build and test

```bash
cd lab03
scripts/build_linux.sh gcc          # or: scripts/build_linux.sh clang
```

```bat
cd lab03
cmake -S . -B build\cmake-msvc -A x64
cmake --build build\cmake-msvc --config Release --parallel
ctest --test-dir build\cmake-msvc -C Release --output-on-failure
build\cmake-msvc\Release\rsatool.exe --kat kat\oaep_vectors.json

rem Or with the helper script:
scripts\build_windows.bat msvc      rem or: gcc / clang
```

`ctest` is run by both scripts:

```bash
cd build/ubuntu-gcc
ctest --output-on-failure
```

### Library linking & environment notes

- **Linux (`scripts/build_linux.sh`):** `rsatool` dynamically links against the
  global OpenSSL 4.x (`libcrypto.so.4`); `rsacore` is a small in-tree library
  built from this repo's sources. The script ignores an ambient
  `OPENSSL_ROOT_DIR` older than 4.0 and falls back to a course prefix such as
  `$HOME/CryptoLib/lib/openssl/gcc` only when the global one is missing or too
  old:
  `OPENSSL_ROOT_DIR="$HOME/CryptoLib/lib/openssl/gcc" scripts/build_linux.sh gcc`.
- **Windows (`cmake` / `scripts\build_windows.bat`):** `rsacore` is built
  statically from this repo's sources, and `rsatool.exe` dynamically links
  against OpenSSL DLLs when available (falling back to static `.lib`/`.a` plus
  Windows system libraries). Set `OPENSSL_ROOT_DIR` (or pass
  `-DOPENSSL_ROOT_DIR=...` / vcpkg toolchain) if OpenSSL 4.0+ is not global;
  `CMakeLists.txt` resolves `libs\openssl\<compiler>` bundles and prepends
  OpenSSL's and MinGW's `bin\` directories to `PATH` during `ctest`. Keep
  OpenSSL's `bin\` on `PATH` when invoking `rsatool.exe` directly against a DLL
  OpenSSL build.

## CLI

```text
rsatool keygen  --bits 3072 --pub pub.pem --priv priv.pem
rsatool encrypt --in msg.bin --pub pub.pem --out ct.bin --label optional
rsatool decrypt --in ct.bin --priv priv.pem --out msg.bin --label optional
rsatool bench   [--runs-rsa N] [--runs-small N] [--runs-large N]
                [--threads N] [--warmup SECONDS] [--out CSV]
rsatool --kat kat/oaep_vectors.json
```

`keygen` also writes `<pub>.der`, `<priv>.der` and `<priv>.json` unless
`--pub-der`, `--priv-der` and `--metadata` override those paths. The metadata
records `creation_time`, `modulus_bits`, `hash` and the four key paths.

Keys may be PEM or DER. Public keys are SubjectPublicKeyInfo; private keys are
PKCS#8 PEM and PKCS#1 DER. Keys below 3072 bits are rejected at load time.
Key generation `--bits` accepts 3072 and 4096 (and any larger value); 4096 is
for the performance comparison.

### Encoding

- File output defaults to raw binary; stdout defaults to hex.
- `--encode hex|base64|raw` overrides both.
- Decrypt encoded input with `--decode hex|base64|raw`.
- Odd-length hex, bad base64, and wrong padding fail closed.

### Direct vs hybrid

Direct OAEP is used when `mLen <= k - 2*hLen - 2`:

| Modulus | `k` | Max direct plaintext |
|---|---:|---:|
| 3072 | 384 | 318 bytes |
| 4096 | 512 | 446 bytes |

Above the limit the CLI switches automatically to AES-256-GCM with a random
256-bit key and 96-bit IV. The AES key is wrapped with RSA-OAEP using the same
optional label. No flag is needed for the switch.

For direct ciphertext there is no header, so the `--label` used at encryption
must be supplied again at decryption. For a hybrid envelope the label is stored
in the authenticated header; an explicitly supplied `--label` must match it.

## Envelope format

```text
RSAENV1\n
{"version":1,"mode":"RSA-OAEP-AES-GCM","rsa_modulus":3072,"hash":"SHA-256",
 "label":"...","wrapped_key":"<base64>","iv":"<base64>",
 "payload_len":N,"tag":"<base64>"}\n
<raw AES-256-GCM ciphertext>
```

The header is one line of canonical JSON (the example wraps for display only).
`RSAENV1` makes the format self-describing. The canonical header **without the
`tag` field** is the GCM AAD, so changing any header value (mode, modulus, hash,
label, wrapped key, IV, payload length) makes tag verification fail. The tag is
verified before any plaintext is written.

## Validation and failure behavior

All of these fail closed and write no output file:

- altered RSA ciphertext, altered AES-GCM ciphertext, altered tag;
- wrong private key, wrong OAEP label, tampered envelope header;
- malformed ciphertext, unsupported key size, bad hex/base64 encoding;
- truncated envelope, bad version/mode/hash, inconsistent `payload_len`.

The `decrypt` command reports only `error: decryption failed`, so an attacker
cannot learn which check failed. `encrypt` and `keygen` report their input
errors because they do not process attacker-controlled ciphertext.

## Tests and KAT

`ctest` runs five tests: OAEP unit tests, hybrid unit tests, negative/edge
tests, the JSON KAT runner and the CLI test. The KAT file contains two
independent RSA-OAEP-SHA256 vectors generated with OpenSSL `pkeyutl` (empty
label and non-empty label); `tests/cli_test.sh` additionally cross-checks PEM
format and OAEP interop with the OpenSSL CLI when it is installed.

The library also carries the optional bonus primitives, covered by the current
Ubuntu/MSVC unit tests but not exposed as CLI flags (the committed MinGW GCC log
predates these additions):

- `rsa::oaepEncryptManual` / `rsa::oaepDecryptManual` — hand-written MGF1,
  XOR masking and OAEP padding validation, interoperable with OpenSSL OAEP.
- `hybrid::aesCtrHmacEncrypt` / `hybrid::aesCtrHmacDecrypt` — AES-256-CTR with
  encrypt-then-MAC HMAC-SHA256, used as the GCM comparison.

```bash
./build/ubuntu-gcc/rsatool --kat kat/oaep_vectors.json
```

## Benchmarks

```bash
cd lab03
PIN_CPU=0-3 THREADS=4 RUNS_RSA=30 RUNS_SMALL=30 RUNS_LARGE=30 \
  WARMUP=1 scripts/run_benchmarks.sh gcc
```

The script defaults to 30/30/100: four CPU-pinned worker threads, 30 runs of
1000 operations for RSA and for AES/hybrid 1 KiB and 1 MiB, and 100 runs of
1 operation for the 100 MiB cases. The committed run used 30 runs at 100 MiB
instead of the policy's 100, so rerun that size before quoting it as final.
The matrix covers RSA 3072/4096,
AES-256-GCM and hybrid encryption/decryption. The command writes per-run CSV
rows; the Python helper writes mean, median, standard deviation, 95% CI and
three grouped-bar comparison plots. Latency is per operation under four-way
concurrency; aggregate throughput is four times the per-op MB/s. See
`BENCHMARKS.md` for the table and method.

To compare the matching Ubuntu and Windows summaries and write
`output/compare/cross_platform_summary.csv` plus charts under
`output/compare/graph/`, run:

```bash
python3 scripts/plot_crossplatform.py
```

## Known limitations

- The whole input is held in memory; there is no streaming envelope writer.
- Private keys are written unencrypted PEM/DER; there is no passphrase
  encryption. On POSIX the tool creates private-key files with mode `0600`
  (`util::writePrivateFile`, checked in `tests/cli_test.sh`); Windows uses the
  default ACL. This is test-key handling only.
- Direct RSA provides no forward secrecy; hybrid mode still uses long-term RSA
  for the key wrap. Production TLS should use ECDHE/ML-KEM.
- OpenSSL is the only implementation; there is no second crypto library for a
  byte-for-byte oracle. OpenSSL CLI checks cover formats and OAEP interop.
- The optional manual OAEP path is best-effort constant-time and is not the CLI
  default. The AES-CTR+HMAC comparison is unit-tested and benchmarked
  separately with `scripts/bench_ctrhmac.sh` (see REPORT §6.11).
- Benchmarks are from two hosts (Ubuntu GCC and Windows MSVC), pinned to
  CPUs 0–3 with four worker threads; the CSVs and environment tables are the
  evidence. Windows has its 18/12 environment log; the committed Ubuntu log
  (17/12) predates governor logging, which the scripts now record (optional
  clean rerun in `docs/missing/benchmarks.md`).

## References

- RFC 8017 (PKCS #1 v2.2): RSAES-OAEP.
- NIST SP 800-38D: AES-GCM.
- NIST FIPS 197 and SP 800-57 for key sizes and AES.
- OpenSSL 4.0.2 EVP/PKEY documentation and CLI `pkeyutl`.
