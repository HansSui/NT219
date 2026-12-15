# Gotchas

Last updated: 2026-12-13

- RSA-OAEP plaintext limit is `k - 2*hLen - 2` bytes (318 at 3072 bits, 446 at
  4096). Off-by-one here breaks the automatic hybrid switch.
- Lab 3 requires OpenSSL **4.0.x or newer**; CMake accepts 4.0.2+ (the Windows
  `D:\cryptolibrary` install is 4.0.3). The build script auto-detects
  `$HOME/CryptoLib/lib/openssl/gcc` or uses `OPENSSL_ROOT_DIR`.
- OpenSSL 4.0.2 `EVP_PKEY_CTX_set0_rsa_oaep_label` takes ownership of an
  `OPENSSL_malloc` buffer; free it only on failure before ownership transfers.
- Decrypt must write nothing on failure, especially after a tag mismatch.
- The GCM tag is not part of its own AAD. Build AAD from the canonical header
  without the `tag` field.
- `wrapped_key`, `iv` and `tag` are base64 in the JSON header but raw bytes in
  the `Envelope` struct; canonical header serialization re-encodes them.
- Base64/hex parsers must reject odd lengths and invalid padding, not silently
  truncate.
- Windows OpenSSL is expected at `D:\cryptolibrary` in this course; use
  `OPENSSL_ROOT_DIR`.
- Lab 1 Crypto++ is static `/MT` on MSVC. Lab 3 links OpenSSL, so the Crypto++
  CRT workaround does not apply.
- Benchmarking 100 MiB × 1000 operations is ~100 GiB; cap block repetitions by
  size and record the block size in the CSV. Current rule: 30 runs × 1000 ops
  up to 8 MiB, 100 MiB = 100 × 1, 1 GiB = 30 × 1. Lab 3's committed 100 MiB
  evidence still shows 30 runs; rerun before quoting.
- Lab 2 AES-NI: `aeskeygenassist` needs a compile-time round constant; a runtime
  loop / register array segfaults. Expand keys with unrolled calls, or reuse the
  existing schedule. `AES` zeroes its raw key and round keys, so the fast path
  must read `round_key_data()` and never assume the key still exists.
- Lab 2 `--impl ni` is deliberately strict (AES-128 + AES CPU only). Benchmark
  scripts default to `IMPL=soft` so the report baseline reproduces. The
  threaded harness copies worker chunks; at AES-NI speed that copy dominates,
  so compare implementations at `THREADS=1`.
- Lab 4 SHAKE `--outlen` is **bits**, not bytes, and must be a multiple of 8;
  fixed-size hashes reject `--outlen` entirely.
- OpenSSL 4.0 returns `const X509_NAME *` from `X509_get_subject_name`. Build a
  fresh `X509_NAME`, add entries, then call `X509_set_subject_name`; casting
  away const breaks compatibility with 3.5.
- `md5_fastcoll` collision blocks only collide for the exact prefix used. For
  the certificate fallback, compute the TBS prefix offset first and align the
  colliding extension to a 64-byte boundary before invoking fastcoll.
- This shell's `OPENSSL_CONF` points at a missing file. Prefix OpenSSL CLI
  commands with `OPENSSL_CONF=/etc/ssl/openssl.cnf`; `hashtool` does not read
  that variable.
- This shell also sets `OPENSSL_ROOT_DIR=/home/han-sui/ENTER` (3.6.4). The build
  scripts ignore a root below the lab minimum: Lab 3 rejects it and uses the
  course 4.0.x prefix, Labs 4–6 accept it. Check `ldd` for `libcrypto.so.4`.
- Lab 4 demos use the local HashClash checkout at `~/Downloads/hashclash`
  (`HASHCLASH_DIR` overrides). `lab04/scripts/build_fastcoll.sh` builds
  `bin/md5_fastcoll` from its `src/md5fastcoll` sources with a small driver
  because the checkout has no Autotools/Boost build here. No download fallback.
- Lab 4 certificate verification is one link only. `signature verified` in
  `hashtool` never means the chain, root, revocation or hostname were checked.
- Lab 5 deterministic ECDSA needs OpenSSL >= 3.2 and the right digest set in
  `EVP_DigestSignInit_ex` (SHA-256 for P-256, SHA-384 for P-384); pass
  `OSSL_SIGNATURE_PARAM_NONCE_TYPE=1` in the same init call. Without the digest
  the nonce-type parameter has no effect. A `--hash` that does not match the
  algorithm is rejected, not silently replaced.
- RFC 6979 §3.2(h)(2) applies one more `V = HMAC_K(V)` before taking the
  candidate. Reusing the post-step-g `V` (missing that HMAC) yields a valid but
  wrong deterministic signature; the RFC A.2.5 byte-exact KAT catches it.
- PSS verification must clear the leftmost `8*emLen - emBits` bits of `DB`
  after the MGF XOR (RFC 8017 §9.2.2.11). Clearing only `maskedDB` makes
  verification fail about half the time at 3072 bits, where one bit is masked.
- `ECDSA_SIG_set0` takes ownership of its `BIGNUM`s. Duplicate before handing
  them over if a C++ RAII wrapper still owns the originals, or the wrapper will
  double-free.
- Lab 5 formula-path arithmetic is not constant-time and is P-256-only; keep it
  behind `--impl formula` and never use it for production secrets.
