# Architecture

Last updated: 2026-12-13

## Repo

```
NT219/
  docs/                  briefs, blueprint, audit notes, memory
  lab01/                 AES modes CLI (Crypto++)
  lab02/                 pure C++ AES core + CTR CLI
  lab03/                 RSA-OAEP + hybrid AES-GCM CLI (OpenSSL 4.0.x)
  lab04/                 hashing, X.509 and attack demos CLI (OpenSSL ≥ 3.0)
  lab05/                 ECDSA-P256 + RSA-PSS-3072 signatures CLI (OpenSSL ≥ 3.2)
```

Each lab is standalone: no cross-lab library, no shared build target. This is
deliberate (see [decisions](decisions.md#2026-11-02-standalone-labs)) so the
grader can build any lab alone and a bug cannot spread across submissions.

## Lab shape

```
labNN/
  CMakeLists.txt         build + tests + install
  README.md              deps, build, CLI, format, limitations
  BENCHMARKS.md          method and matrix
  REPORT.md              lab report section
  src/                   core library + CLI
  tests/                 Catch2 unit tests, KAT, CLI test
  kat/                   JSON vectors
  scripts/               build, benchmark, summarize, plot
  output/                curated logs, CSVs, plots
```

Dependency direction inside a lab: `main.cpp` → core library → crypto library.
Tests link the same core library, never duplicate crypto logic. The CLI owns
file I/O and argument parsing; the core owns crypto and format validation.

## Lab 3 modules

| Module | Responsibility |
|---|---|
| `rsa` (`src/rsa.*`) | RSA keygen, OAEP-SHA256 encrypt/decrypt, label, size checks |
| `keyio` (inside `rsa.*`) | PEM/DER encode/load, metadata JSON |
| `hybrid` (`src/hybrid.*`) | AES-256-GCM, envelope encrypt/decrypt |
| `envelope` (inside `hybrid.*`) | versioned JSON header serialize/parse, AAD binding |
| `util` (`src/util.hpp`) | hex/base64, JSON escape, file I/O |
| `main` | CLI, encoding, `--kat`, `bench` |

The envelope is `RSAENV1\n` + one-line canonical JSON header + raw AES-GCM
ciphertext. The header (minus the tag) is the GCM AAD, so any field tamper fails
authentication. Direct RSA-OAEP ciphertext has no header and is exactly one
modulus long.

## Lab 4 modules

| Module | Responsibility |
|---|---|
| `hashcore` (`src/hash_core.*`) | EVP SHA-2/SHA-3/SHAKE, name/outlen validation, stream/mmap, KAT |
| `sha256ext` (`src/sha256_ext.*`) | minimal SHA-256 and length-extension state continuation |
| `x509` (`src/x509_inspect.*`) | PEM/DER parse, field extraction, one-link signature verify |
| `io` (`src/io.hpp`) | read-only mmap (`MapViewOfFile` / `mmap`) |
| `util` / `minijson` | hex/base64/file helpers, KAT JSON parser |
| `main` | CLI: `hash`, `cert`, `lenext`, `bench`, `--kat` |

`hashtool` never builds a certificate chain: `cert --issuer` verifies one link
and reports chain/root trust as not evaluated. The SHA-256 implementation is
not the hash backend; it exists only so `lenext` can continue a published MAC
state. Demos are offline files under `demos/` and are never called by the tool.

## Lab 5 modules

| Module | Responsibility |
|---|---|
| `keyio` (`src/keyio.*`) | OpenSSL keygen, PEM/DER load/encode, algorithm/curve/size validation |
| `ecdsa` (`src/ecdsa.*`) | EVP ECDSA-P256/SHA-256 and P-384/SHA-384 with RFC 6979 (`nonce-type=1`), DER↔raw |
| `rsapss` (`src/rsapss.*`) | EVP RSA-PSS-3072/SHA-256, salt 32, MGF1-SHA256 |
| `formula` (`src/formula.*`) | Bonus EC point arithmetic, Fermat inversion, modexp, PSS, RFC 6979 HMAC-DRBG |
| `util` / `minijson` | hex/base64/file helpers, KAT JSON parser |
| `main` | CLI: keygen, sign, verify, batch, bench, `--kat` |

`--impl evp` is the default and the production path. `--impl formula` is a
P-256-only, deliberately non-constant-time bonus path; it is tested against EVP
and the RFC 6979 vector but must never become the default. ECDSA signatures are
DER by default (raw = 64-byte `r||s` on P-256, 96-byte on P-384); RSA-PSS
signatures are the raw 384-byte block (base64 optional, DER rejected).

## Lab 6 modules

| Module | Responsibility |
|---|---|
| `pq` (`src/pq.*`) | OpenSSL EVP ML-DSA-44/65/87 and ML-KEM-512/768/1024 keygen/sign/verify/encaps/decaps; SPKI/PKCS#8 PEM/DER; deterministic seeds for KATs |
| `pqcert` (`src/pqcert.*`) | teaching JSON certificate, canonical length-prefixed signing input, issue/verify |
| `util` / `minijson` | hex/base64/file helpers, certificate and KAT JSON parser |
| `main` | CLI: keygen, sign, verify, encaps, decaps, cert, batch, bench, `--kat` |

Uses OpenSSL ≥ 3.5 (course 4.0.2). ML-KEM decapsulation follows implicit
rejection: a tampered ciphertext returns a pseudorandom secret, so tests
compare secrets rather than expecting an error. The certificate is not X.509.
